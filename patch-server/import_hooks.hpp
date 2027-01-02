#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include <vector>

#include "../shared/import_slots.h"

// v2.0.0. It includes no PS5 headers, so that tests/import_hooks_test.cpp can build it on the PC.

constexpr size_t kHookedImports = 2;  // sceVideoOutOpen, sceVideoOutRegisterBuffers

struct import_hook
{
    char nid[12];
    uintptr_t target;  // the real function
    uintptr_t hook;    // ours
};

// what the kernel reports about a module of the game
struct module_view
{
    const char* path;
    unsigned long dynsec;
    uintptr_t mapbase;
    size_t mapsize;
};

// what is known about it, kept between module loads
struct hfr_module
{
    uintptr_t mapbase;
    bool table_ok;      // its import table could be used
    bool search_again;  // its whole memory can still be searched on a later load (a fallback)
    std::vector<import_slot> slots;
};

/**
 * Hooks the module's imports. It is called again on every module load, at the cost of
 * one read per slot, to retry a failed write and to restore a hook that the system
 * overwrote when it linked a slot later. waited belongs to the game: only its first
 * module that is searched in vain waits for the system to link the game. A module where
 * only one function is found waits too, apart from that one. Returns how many slots hold
 * their hook.
 **/
size_t hook_module(const pid_t pid, const module_view& mod, const import_hook (&hooks)[kHookedImports], hfr_module& state, bool& waited);
