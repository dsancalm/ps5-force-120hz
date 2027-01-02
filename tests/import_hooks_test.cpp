// PC tests for patch-server/import_hooks.cpp (v2.0.0): what is done with a game's
// sceVideoOut slots on each module load. The search of the whole memory, with the
// game stopped, must only be used as an exception and a limited number of times. A slot that
// was not ready, or was overwritten, must get its hook on a later load.

#include "../patch-server/import_hooks.hpp"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <map>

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

static const uintptr_t kOpen = 0x900001000, kRegBuf = 0x900002000, kHookOpen = 0x900003000, kHookRegBuf = 0x900004000;
static const uintptr_t kSlotA = 0x800001000, kSlotB = 0x800001008, kUnlinked = 0x506, kForeign = 0xa00000000;
static const import_hook kHooks[kHookedImports] = {{"Up36PTk687E", kOpen, kHookOpen}, {"w3BY+tAEiQY", kRegBuf, kHookRegBuf}};
static const module_view kMod = {"eboot.bin", 0, 0x800000000, 0x100000};

static std::map<uintptr_t, uintptr_t> g_mem;  // the slots of the game
static int g_table;                           // what import_slots_find() answers
static int g_scans, g_table_reads;
static int g_scan_after;  // searches that find nothing, because the game is not linked yet
static bool g_write_fails, g_waited;
static long g_slept_us;  // with the game stopped
static bool g_links_on_sleep;  // the system links kSlotB while the server waits
static int g_links_after;  // reads until the system links kSlotA and kSlotB, 0 for never

extern "C" int import_slots_find(const unsigned long, const uintptr_t, const size_t, const char* const*, const size_t, struct import_slot* out, const size_t)
{
    g_table_reads++;
    if (g_table == 2)
    {
        out[0] = {kSlotA, 0};
        out[1] = {kSlotB, 1};
    }
    return g_table;
}
extern "C" bool import_slot_ready(const int, const uintptr_t, const uintptr_t value, const uintptr_t target)
{
    return value == target;
}
extern "C" int import_slots_scan(const int, const uintptr_t, const size_t, const uintptr_t* targets, const size_t, struct import_slot* out, const size_t)
{
    int n = 0;
    if (++g_scans > g_scan_after)
    {
        for (const auto& [addr, value] : g_mem)
        {
            for (size_t i = 0; i < kHookedImports; i++)
            {
                if (value == targets[i])
                {
                    out[n++] = {addr, i};
                }
            }
        }
    }
    return n;
}
extern "C" int userland_copyout_(pid_t, intptr_t addr, void* buf, size_t len, const char*)
{
    if (g_links_after && --g_links_after == 0)
    {
        g_mem[kSlotA] = kOpen;
        g_mem[kSlotB] = kRegBuf;
    }
    memcpy(buf, &g_mem[(uintptr_t)addr], len);
    return 0;
}
extern "C" int userland_copyin_(pid_t, const void* buf, intptr_t addr, size_t len, const char*)
{
    if (g_write_fails)
    {
        return -1;
    }
    memcpy(&g_mem[(uintptr_t)addr], buf, len);
    return 0;
}
extern "C" int usleep(useconds_t us)
{
    g_slept_us += us;
    if (g_links_on_sleep)
    {
        g_mem[kSlotB] = kRegBuf;
    }
    return 0;
}
extern "C" void evlog(const char*, ...)
{
}

static void reset(const int table, const uintptr_t a, const uintptr_t b)
{
    g_mem = {{kSlotA, a}, {kSlotB, b}};
    g_table = table;
    g_scans = g_table_reads = 0;
    g_write_fails = g_waited = g_links_on_sleep = false;
    g_slept_us = 0;
    g_links_after = g_scan_after = 0;
}

int main(void)
{
    hfr_module s = {};
    reset(2, kOpen, kRegBuf);
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_mem[kSlotA] == kHookOpen && g_mem[kSlotB] == kHookRegBuf, "each slot gets its own hook");
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_scans == 0 && g_table_reads == 1, "a hooked game costs neither a search nor a table read on later loads");
    g_mem[kSlotA] = kOpen;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_mem[kSlotA] == kHookOpen, "a hook the system overwrote is put back");

    s = {};
    reset(0, 0, 0);
    hook_module(1, kMod, kHooks, s, g_waited);
    hook_module(1, kMod, kHooks, s, g_waited);
    EXPECT(g_scans == 0 && g_table_reads == 1, "a module that doesn't import them is never searched");

    s = {};
    reset(2, kOpen, kRegBuf);
    g_write_fails = true;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 0, "a failed write is not counted as hooked");
    g_write_fails = false;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2, "and it is tried again on the next load");

    s = {};
    reset(2, kUnlinked, kUnlinked);
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 0 && g_scans == 0 && g_mem[kSlotA] == kUnlinked, "a game not linked yet is left alone, without a search");
    g_mem = {{kSlotA, kOpen}, {kSlotB, kRegBuf}};
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_scans == 0, "and hooked once it is linked");

    s = {};
    reset(2, kUnlinked, kUnlinked);
    g_links_after = 9;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_scans == 0, "a game being linked right now is hooked without another module load");

    s = {};
    reset(2, kForeign, kForeign);
    for (int i = 0; i < 5; i++)
    {
        hook_module(1, kMod, kHooks, s, g_waited);
    }
    EXPECT(g_scans == 1, "slots that are never ready cost one search, not one per load");
    EXPECT(g_mem[kSlotA] == kForeign && g_mem[kSlotB] == kForeign, "and someone else's hook stays");

    s = {};
    reset(-1, 0, 0);
    g_mem[0x800005000] = kOpen;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 1 && g_mem[0x800005000] == kHookOpen, "without a usable table the old search still finds the slot");
    for (int i = 0; i < 5; i++)
    {
        EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 1, "and keeps it hooked, counted once");
    }
    EXPECT(g_scans == 3, "searching again after a wait and on the next load, for a slot linked later, and never again");

    s = {};
    reset(-1, kOpen, 0);
    g_links_on_sleep = true;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_mem[kSlotB] == kHookRegBuf && s.slots.size() == 2,
           "a game linked only in part gets its second hook without another module load, and the first one once");

    // The search is fast, so it can end before the system links the game. Then the game
    // would never get 120Hz if it counted as done.
    for (const int late : {1, 2})
    {
        s = {};
        reset(-1, 0, 0);
        g_mem[0x800005000] = kOpen;
        g_scan_after = late;
        const size_t first = hook_module(1, kMod, kHooks, s, g_waited);
        EXPECT(first == (late == 1 ? 1u : 0u), "a game linked just after the search is hooked without another module load");
        EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 1 && g_mem[0x800005000] == kHookOpen, "and one linked later, on the next load");
    }

    // The game itself may import only sceVideoOutOpen, and another module may be linked later.
    s = {};
    reset(-1, kOpen, 0);
    hook_module(1, kMod, kHooks, s, g_waited);
    s = {};
    g_links_on_sleep = true;
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 1 && g_mem[kSlotB] == kHookRegBuf, "a module that imports one function does not use up the wait of the others");

    s = {};
    reset(-1, 0, 0);
    for (int i = 0; i < 5; i++)
    {
        hook_module(1, kMod, kHooks, s, g_waited);
    }
    EXPECT(g_scans == 3, "a module without a usable table or slots is not searched on every load");

    // Most modules don't import sceVideoOut, so one wait each would freeze the game for seconds.
    reset(-1, 0, 0);
    for (int i = 0; i < 40; i++)
    {
        s = {};
        hook_module(1, kMod, kHooks, s, g_waited);
    }
    EXPECT(g_slept_us == 100 * 1000 && g_scans == 41, "40 modules without a usable table or slots cost one wait in all, not one each");

    s = {};
    reset(-1, kOpen, kRegBuf);
    EXPECT(hook_module(1, kMod, kHooks, s, g_waited) == 2 && hook_module(1, kMod, kHooks, s, g_waited) == 2 && g_scans == 1 && g_slept_us == 0,
           "a module with both functions hooked is not searched again");

    s = {};
    reset(2, kForeign, kForeign);
    module_view moved = kMod;
    moved.mapbase += 0x100000;
    hook_module(1, kMod, kHooks, s, g_waited);
    hook_module(1, kMod, kHooks, s, g_waited);
    hook_module(1, moved, kHooks, s, g_waited);
    hook_module(1, moved, kHooks, s, g_waited);
    EXPECT(g_table_reads == 2, "another module under the same handle is looked at from scratch");
    EXPECT(g_scans == 2, "and can be searched, even if the previous one already was");

    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("import_hooks tests passed");
    return 0;
}
