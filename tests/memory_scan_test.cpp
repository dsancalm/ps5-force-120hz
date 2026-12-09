// PC tests for shared/memory_scan.c (v1.6.1): the scans that find the game's
// sceVideoOut import slot and the SceShellCore hook sites. Built and run by the
// CI job "host-tests" (tests/run.sh), with a fake userland_copyout over a buffer.

#include "../shared/memory.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
}

int main(void)
{
    test_scan_data();
    test_scan_pattern();
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("memory_scan tests passed");
    return 0;
}
