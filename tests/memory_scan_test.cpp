// PC tests for shared/memory_scan.c (v1.6.1): the scans that find the game's
// sceVideoOut import slot and the SceShellCore hook sites. Built and run by the
// CI job "host-tests" (tests/run.sh), with a fake userland_copyout over a buffer.

#include "../shared/memory.h"
#include "../patch-server/videoout_relocate.hpp"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

static int failures = 0;

#define EXPECT(cond, why)                                                 \
    do                                                                    \
    {                                                                     \
        if (!(cond))                                                      \
        {                                                                 \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, why); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

// the "module" the scans read: [kBase, kBase + g_mem.size())
static const uintptr_t kBase = 0x100000;
static std::vector<uint8_t> g_mem;
static uintptr_t g_hole_start = 0, g_hole_end = 0;  // unreadable range, if any
static size_t g_reads = 0, g_reads_outside = 0;
static bool g_write_fail = false;

extern "C" int userland_copyin_(pid_t, const void* buf, intptr_t addr, size_t len, const char*)
{
    if (g_write_fail || (uintptr_t)addr < kBase || (uintptr_t)addr + len > kBase + g_mem.size()) return -1;
    memcpy(g_mem.data() + ((uintptr_t)addr - kBase), buf, len);
    return 0;
}

extern "C" int userland_copyout_(pid_t, intptr_t addr, void* buf, size_t len, const char*)
{
    g_reads++;
    const uintptr_t a = (uintptr_t)addr;
    if (a < kBase || a + len > kBase + g_mem.size())
    {
        g_reads_outside++;
        return -1;
    }
    if (a < g_hole_end && a + len > g_hole_start)
    {
        return -1;  // buf is left as it was, like a failed mdbg read
    }
    memcpy(buf, g_mem.data() + (a - kBase), len);
    return 0;
}

extern "C" int sceKernelUsleep(int)
{
    return 0;
}

static const uint64_t kSym = 0x7fff12345678ull;  // an import slot holds the symbol's address
static const char* kPattern = "48 c7 c0 52 02 00 00 49 89 ca 0f 05";  // patch_signal.cpp
static const uint8_t kPatternBytes[] = {0x48, 0xc7, 0xc0, 0x52, 0x02, 0x00, 0x00, 0x49, 0x89, 0xca, 0x0f, 0x05};

static void module(const size_t size, const uint8_t fill)
{
    g_mem.assign(size, fill);
    g_hole_start = g_hole_end = 0;
    g_reads = g_reads_outside = 0;
    g_write_fail = false;
}

static void put_sym(const size_t off)
{
    memcpy(g_mem.data() + off, &kSym, sizeof(kSym));
}

static void put_pattern(const size_t off)
{
    memcpy(g_mem.data() + off, kPatternBytes, sizeof(kPatternBytes));
}

static uintptr_t scan_sym(void)
{
    return pid_chunk_scan_data(1, kBase, g_mem.size(), &kSym, sizeof(kSym), 0);
}

static uintptr_t scan_pattern(const size_t offset)
{
    return pid_chunk_scan(1, kBase, g_mem.size(), kPattern, offset);
}

static void test_scan_data(void)
{
    // v1.6 stopped one chunk early: a game whose sceVideoOutOpen slot sat in the
    // last 8 KiB of a module silently got no 120Hz
    module(96 * 1024, 0);
    put_sym(96 * 1024 - 8);
    EXPECT(scan_sym() == kBase + 96 * 1024 - 8, "a slot in the module's last 8 bytes is found");
    EXPECT(g_reads_outside == 0, "the scan never reads past the end of the module");

    module(96 * 1024, 0);
    put_sym(8184);
    EXPECT(scan_sym() == kBase + 8184, "the last 8-byte slot of a chunk (offset 8184) is found");

    module(96 * 1024, 0);
    put_sym(8190);
    EXPECT(scan_sym() == kBase + 8190, "a value across a chunk border is found");

    // which slot gets patched must not change by accident: the GOT and
    // SceShellCore's onNewProcess pointer are patched where v1.6 found them
    module(96 * 1024, 0);
    put_sym(100);
    put_sym(40 * 1024);
    EXPECT(scan_sym() == kBase + 40 * 1024, "with matches in two chunks the later chunk's one wins, as before");
    module(96 * 1024, 0);
    put_sym(100);
    put_sym(200);
    EXPECT(scan_sym() == kBase + 100, "with two matches in one chunk the first one wins, as before");

    module(8 * 1024, 0);
    put_sym(0);
    EXPECT(scan_sym() == kBase, "a module of exactly one chunk is scanned (v1.6 read nothing)");

    // v1.6: mem_sz - chunk_size wrapped around and the loop read far past the module
    module(4096, 0);
    put_sym(4088);
    EXPECT(scan_sym() == kBase + 4088 && g_reads_outside == 0, "a module smaller than a chunk is scanned to its end, and no further");
    module(4, 0xff);
    EXPECT(scan_sym() == 0 && g_reads_outside == 0, "a module smaller than the value finds nothing and reads nothing outside");
    module(0, 0);
    EXPECT(scan_sym() == 0 && g_reads == 0, "an empty module reads nothing");

    // a failed read must not be scanned with the previous chunk's bytes: that
    // reported the match at the wrong address, and the hook was written there
    module(32 * 1024, 0);
    put_sym(100);
    g_hole_start = kBase + 8 * 1024;
    g_hole_end = kBase + 16 * 1024;
    EXPECT(scan_sym() == kBase + 100, "an unreadable chunk is skipped, not reported with stale bytes");
    module(32 * 1024, 0);
    put_sym(8 * 1024 - 8);
    g_hole_start = kBase + 8 * 1024;
    g_hole_end = kBase + 16 * 1024;
    EXPECT(scan_sym() == kBase + 8 * 1024 - 8, "a chunk followed by an unreadable one is still scanned");
}

static void test_scan_pattern(void)
{
    module(96 * 1024, 0x90);
    put_pattern(8192 - 5);
    EXPECT(scan_pattern(0) == kBase + 8192 - 5, "a pattern across a chunk border is found");

    module(96 * 1024, 0x90);
    put_pattern(96 * 1024 - sizeof(kPatternBytes));
    EXPECT(scan_pattern(0) == kBase + 96 * 1024 - sizeof(kPatternBytes), "a pattern at the module's very end is found");
    EXPECT(g_reads_outside == 0, "the pattern scan never reads past the end of the module");

    module(96 * 1024, 0x90);
    put_pattern(8192 - 5);
    put_pattern(50 * 1024);
    EXPECT(scan_pattern(0) == kBase + 8192 - 5, "the first match wins, as before");
    EXPECT(scan_pattern(3) == kBase + 8192 - 5 + 3, "the pattern offset is added to the match");

    module(4096, 0x90);
    put_pattern(4096 - sizeof(kPatternBytes));
    EXPECT(scan_pattern(0) == kBase + 4096 - sizeof(kPatternBytes) && g_reads_outside == 0, "a module smaller than a chunk is scanned to its end, and no further");

    // null / empty / invalid patterns must reject without reading target memory
    module(4096, 0x90);
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), nullptr, 0) == 0 && g_reads == 0, "null pattern reads nothing");
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), "", 0) == 0 && g_reads == 0, "empty pattern reads nothing");
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), "   \t\n", 0) == 0 && g_reads == 0, "whitespace-only pattern reads nothing");
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), "48 c", 0) == 0 && g_reads == 0, "odd nibble pattern reads nothing");
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), "48 zz", 0) == 0 && g_reads == 0, "invalid hex pattern reads nothing");

    // null / empty data must reject without reading target memory
    EXPECT(pid_chunk_scan_data(1, kBase, g_mem.size(), nullptr, 8, 0) == 0 && g_reads == 0, "null data reads nothing");
    EXPECT(pid_chunk_scan_data(1, kBase, g_mem.size(), &kSym, 0, 0) == 0 && g_reads == 0, "zero data_sz reads nothing");

    // single '?' and '??' wildcards both match any byte
    module(4096, 0xaa);
    put_pattern(512);
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), "48 ? c0 ?? 02 00", 0) == kBase + 512, "single and double wildcards match");
    EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), "48\tc7\nC0", 1) == kBase + 513, "uppercase hex, tabs/newlines, and offset work");
}

static void test_long_patterns_and_retries(void)
{
    for (const int len : {65, 66, PATTERN_MAX_BYTES})
    {
        module(16384, 0);
        std::string pattern;
        for (int i = 0; i < len; ++i) pattern += "ab ";
        memset(g_mem.data() + 8191, 0xab, len);
        EXPECT(pid_chunk_scan(1, kBase, g_mem.size(), pattern.c_str(), 0) == kBase + 8191,
               "maximum-length patterns crossing a chunk boundary are found");
    }
    module(16384, 0);
    put_sym(100);
    const uintptr_t hook = 0x12345;
    g_write_fail = true;
    EXPECT(!relocate_videoout_import(1, kBase, g_mem.size(), kSym, hook), "failed write requires retry");
    g_write_fail = false;
    EXPECT(relocate_videoout_import(1, kBase, g_mem.size(), kSym, hook), "write succeeds on retry");
    uintptr_t stored = 0;
    memcpy(&stored, g_mem.data() + 100, sizeof(stored));
    EXPECT(stored == hook, "retry installs hook");
    EXPECT(relocate_videoout_import(1, kBase, g_mem.size(), kSym, hook), "missing import after complete scan is okay");
    g_hole_start = kBase + 8192;
    g_hole_end = kBase + 16384;
    EXPECT(!relocate_videoout_import(1, kBase, g_mem.size(), kSym, hook), "incomplete scan requires retry");
    g_hole_start = g_hole_end = 0;
    EXPECT(relocate_videoout_import(1, kBase, g_mem.size(), kSym, hook), "scan succeeds after read failure clears");
    EXPECT(!relocate_videoout_import(1, kBase, g_mem.size(), 0, hook), "unresolved symbol requires retry");
}

static void test_pattern_compile(void)
{
    int16_t buf[16] = {};
    EXPECT(PatternCompile(nullptr, buf, 16) == 0, "null signature fails");
    EXPECT(PatternCompile("48", nullptr, 16) == 0, "null output fails");
    EXPECT(PatternCompile("48", buf, 0) == 0, "zero capacity fails");
    EXPECT(PatternCompile("", buf, 16) == 0, "empty signature fails");
    EXPECT(PatternCompile("4", buf, 16) == 0, "single trailing nibble fails");
    EXPECT(PatternCompile("4g", buf, 16) == 0, "bad low nibble fails");
    EXPECT(PatternCompile("g4", buf, 16) == 0, "bad high nibble fails");
    EXPECT(PatternCompile("01 02 03", buf, 2) == 0, "overflowing capacity fails");
    EXPECT(PatternCompile("? ? ?", buf, 2) == 0, "overflowing capacity with wildcards fails");

    const size_t n = PatternCompile("  0a FF ? ?? 4B  ", buf, 16);
    EXPECT(n == 5, "valid signature compiles to 5 entries");
    EXPECT(buf[0] == 0x0a && buf[1] == 0xff && buf[2] == -1 && buf[3] == -1 && buf[4] == 0x4b,
           "compiled bytes and wildcards match expected values");

    const uint8_t hay[] = {0x00, 0x0a, 0xff, 0x12, 0x34, 0x4b, 0x99};
    EXPECT(PatternScanCompiled(hay, sizeof(hay), buf, n, 0) == (uintptr_t)(hay + 1),
           "PatternScanCompiled finds compiled pattern");
    EXPECT(PatternScanCompiled(hay, 4, buf, n, 0) == 0,
           "PatternScanCompiled returns 0 when pattern exceeds module_size");
    EXPECT(PatternScanCompiled(nullptr, sizeof(hay), buf, n, 0) == 0,
           "PatternScanCompiled rejects null module_base");
    EXPECT(PatternScanCompiled(hay, sizeof(hay), nullptr, n, 0) == 0,
           "PatternScanCompiled rejects null pattern");
    EXPECT(PatternScanCompiled(hay, sizeof(hay), buf, 0, 0) == 0,
           "PatternScanCompiled rejects empty pattern");

    // pattern exceeding PATTERN_MAX_BYTES is rejected by PatternScan
    std::string huge;
    for (int i = 0; i <= PATTERN_MAX_BYTES; i++)
    {
        huge += "90 ";
    }
    EXPECT(PatternScan(hay, sizeof(hay), huge.c_str(), 0) == 0,
           "PatternScan rejects signature longer than PATTERN_MAX_BYTES");
}

int main(void)
{
    test_scan_data();
    test_scan_pattern();
    test_pattern_compile();
    test_long_patterns_and_retries();
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("memory_scan tests passed");
    return 0;
}
