#include "videoout_relocate.hpp"

#include "../shared/macro.h"
#include "../shared/memory.h"
#include "../shared/proc_rw.h"

bool relocate_videoout_import(int pid, uintptr_t mapbase, size_t mapsize,
                              uintptr_t original, uintptr_t hook)
{
    if (!original)
    {
        return false;
    }
    bool complete = false;
    const uintptr_t slot = pid_chunk_scan_data_checked(pid, mapbase, mapsize, &original, sizeof(original), 0, &complete);
    if (slot && userland_copyin(pid, &hook, slot, sizeof(hook)) != 0)
    {
        return false;
    }
    return complete;
}
