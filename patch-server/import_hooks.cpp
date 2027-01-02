#include "import_hooks.hpp"

#include <stdio.h>
#include <unistd.h>

#include "../shared/evlog.h"
#include "../shared/notify.h"
#include "../shared/proc_rw.h"

constexpr size_t kMaxSlots = 16;  // per module and search

/**
 * Points every slot that is ready at its hook. Returns how many slots hold their hook.
 **/
static size_t write_slots(const pid_t pid, const import_hook (&hooks)[kHookedImports], const hfr_module& state)
{
    size_t hooked = 0;
    for (const import_slot& slot : state.slots)
    {
        const import_hook& h = hooks[slot.which];
        uintptr_t value = 0;
        if (userland_copyout(pid, slot.addr, &value, sizeof(value)) != 0)
        {
            continue;
        }
        if (value == h.hook)
        {
            hooked++;
        }
        else if (import_slot_ready(pid, slot.addr, value, h.target))
        {
            const int r = userland_copyin(pid, &h.hook, slot.addr, sizeof(h.hook));
            printf("%s slot 0x%lx: 0x%lx -> 0x%lx (%d)\n", h.nid, slot.addr, value, h.hook, r);
            hooked += r == 0;
        }
    }
    return hooked;
}

/**
 * Fallback, and the only method before v2.0.0. Searches the module's whole memory for
 * the functions' addresses, with the game stopped. Slots that already hold a hook are
 * not found again.
 **/
static void scan_slots(const pid_t pid, const module_view& mod, const import_hook (&hooks)[kHookedImports], hfr_module& state)
{
    const uintptr_t targets[kHookedImports] = {hooks[0].target, hooks[1].target};
    import_slot found[kMaxSlots] = {};
    const int n = import_slots_scan(pid, mod.mapbase, mod.mapsize, targets, kHookedImports, found, kMaxSlots);
    if (n > 0)
    {
        state.slots.insert(state.slots.end(), found, found + n);
    }
    evlog("pid %d: searched the memory of %s (%zu KB), %d slot(s) found", pid, mod.path, mod.mapsize / 1024, n);
}

static bool found_both(const hfr_module& state)
{
    bool found[kHookedImports] = {};
    for (const import_slot& slot : state.slots)
    {
        found[slot.which] = true;
    }
    return found[0] && found[1];
}

size_t hook_module(const pid_t pid, const module_view& mod, const import_hook (&hooks)[kHookedImports], hfr_module& state, bool& waited)
{
    const bool first_time = state.mapbase != mod.mapbase;
    if (first_time)
    {
        state = {};
        state.mapbase = mod.mapbase;
        const char* const nids[kHookedImports] = {hooks[0].nid, hooks[1].nid};
        import_slot found[kMaxSlots] = {};
        const int n = import_slots_find(mod.dynsec, mod.mapbase, mod.mapsize, nids, kHookedImports, found, kMaxSlots);
        state.table_ok = n >= 0;
        state.search_again = n != 0;
        if (state.table_ok)
        {
            state.slots.assign(found, found + n);
        }
        else
        {
            scan_slots(pid, mod, hooks, state);
            if (!found_both(state) && (!waited || !state.slots.empty()))
            {
                // The game may not be linked yet, or only in part, and there may not be another
                // module load (see below). A slot that is already hooked is not found again.
                // A module with one function may import only that one, so it leaves the game's wait
                // to the others.
                waited = waited || state.slots.empty();
                write_slots(pid, hooks, state);
                usleep(100 * 1000);
                scan_slots(pid, mod, hooks, state);
            }
        }
    }
    size_t hooked = write_slots(pid, hooks, state);
    // The system may still be linking the game inside the kernel, even with the game
    // stopped. It gets 100 ms, because there may not be another module load to retry on.
    for (int i = 0; first_time && !hooked && !state.slots.empty() && i < 50; i++)
    {
        usleep(2000);
        hooked = write_slots(pid, hooks, state);
    }
    // The slots may not be linked yet. If they still aren't on the next load, the memory is
    // searched once. Without a usable table it is searched again then, unless both functions
    // were found, because the first search only finds the slots that were already linked.
    if (!first_time && state.search_again && (state.table_ok ? !hooked : !found_both(state)))
    {
        state.search_again = false;
        scan_slots(pid, mod, hooks, state);
        hooked = write_slots(pid, hooks, state);
    }
    return hooked;
}
