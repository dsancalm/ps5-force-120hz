// PC tests for shared/proc_rw.c: writing into another process must change exactly the
// requested bytes. On firmware above 8.20 the SDK writes by physical page, and until its
// commit 1af8c2c its fallback (crt/kernel_procio.c) limited each page to the total length
// instead of the remaining one, so a call that spans pages wrote over the game's memory.
// Usage: proc_rw_test <firmware>, one per run, because proc_rw.c reads the firmware once.

#include "../shared/proc_rw.h"

#include <ps5/kernel.h>
#include <ps5/mdbg.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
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

static const size_t kPage = 0x1000;
static const intptr_t kBase = 0x800000000;
static uint32_t g_fw;
static std::vector<unsigned char> g_mem;  // the target process, from kBase
static size_t g_mapped;                   // bytes of g_mem that are mapped
static int g_mdbg_writes, g_sdk_writes;
static bool g_silent;  // the SDK says it wrote, but didn't

extern "C" uint32_t kernel_get_fw_version(void)
{
    return g_fw;
}
extern "C" int mdbg_copyout(pid_t, intptr_t addr, void* buf, size_t len)
{
    if (addr - kBase + len > g_mapped)
    {
        return -1;
    }
    memcpy(buf, &g_mem[addr - kBase], len);
    return 0;
}
extern "C" int mdbg_copyin(pid_t, const void* buf, intptr_t addr, size_t len)
{
    g_mdbg_writes++;
    if (g_fw > 0x820ffff || addr - kBase + len > g_mapped)
    {
        return -1;
    }
    memcpy(&g_mem[addr - kBase], buf, len);
    return 0;
}
// same page steps as the SDK's fallback before 1af8c2c, including its wrong limit
extern "C" int kernel_proc_copyin(pid_t, const void* buf, intptr_t addr, size_t len)
{
    g_sdk_writes++;
    if (g_silent)
    {
        return 0;
    }
    size_t step;
    for (size_t i = 0; i < len; i += step)
    {
        const size_t off = addr - kBase + i;
        if (off >= g_mapped)
        {
            return -1;
        }
        step = std::min(kPage - off % kPage, len);
        memcpy(&g_mem[off], (const unsigned char*)buf + i, step);
    }
    return 0;
}

static void reset()
{
    g_mem.assign(4 * kPage, 0xaa);
    g_mapped = 3 * kPage;
    g_mdbg_writes = g_sdk_writes = 0;
}

// writes len bytes at off and checks that nothing else changed
static void check_write(const size_t off, const size_t len, const char* why)
{
    reset();
    std::vector<unsigned char> src(len);
    for (size_t i = 0; i < len; i++)
    {
        src[i] = (unsigned char)(i * 7 + 1);
    }
    std::vector<unsigned char> want = g_mem;
    std::copy(src.begin(), src.end(), want.begin() + off);
    EXPECT(userland_copyin_(1, src.data(), kBase + off, len, "test") == 0, why);
    EXPECT(g_mem == want, why);
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        return 2;
    }
    g_fw = (uint32_t)strtoul(argv[1], nullptr, 16);

    if (g_fw > 0x1442ffff)
    {
        reset();
        const long v = 1;
        EXPECT(userland_copyin_(1, &v, kBase, sizeof(v), "test") != 0, "a firmware nobody checked must fail");
        EXPECT(g_mdbg_writes == 0 && g_sdk_writes == 0, "a firmware nobody checked must not be written");
    }
    else
    {
        check_write(0x100, 8, "a pointer inside a page");
        check_write(kPage - 8, 8, "a pointer at the end of a page");
        check_write(kPage - 3, 8, "a pointer across two pages must not spill past its end");
        check_write(0, kPage + 1000, "a shellcode that starts a page");
        check_write(kPage - 100, kPage + 200, "a shellcode over three pages");

        const bool by_page = g_fw > 0x820ffff;
        EXPECT(by_page ? g_sdk_writes > 0 : g_sdk_writes == 0, "mdbg up to 8.20, the SDK's page writes above");

        reset();
        const std::vector<unsigned char> before = g_mem;
        const long v = 1;
        EXPECT(userland_copyin_(1, &v, kBase + g_mapped - 4, sizeof(v), "test") != 0, "a write into unmapped memory must be reported");
        EXPECT(g_mem == before, "a write that can't be completed must not leave half a pointer");

        if (by_page)
        {
            reset();
            g_silent = true;
            EXPECT(userland_copyin_(1, &v, kBase, sizeof(v), "test") != 0, "a write that never happened must not pass for a hook");
            g_silent = false;
        }
    }

    if (failures)
    {
        fprintf(stderr, "proc_rw_test %s: %d failure(s)\n", argv[1], failures);
        return 1;
    }
    printf("proc_rw tests passed (firmware %s)\n", argv[1]);
    return 0;
}
