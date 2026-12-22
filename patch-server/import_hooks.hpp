#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include <vector>

#include "../shared/import_slots.h"

// v2.0.0. Kept free of PS5 headers so tests/import_hooks_test.cpp can build it on the PC.

constexpr size_t kHookedImports = 2;  // sceVideoOutOpen, sceVideoOutRegisterBuffers

struct import_hook
{
    char nid[12];
    uintptr_t target;  // the real function
    uintptr_t hook;    // ours
};

// what the kernel says about a module of the game
struct module_view
{
    const char* path;
    unsigned long dynsec;
    uintptr_t mapbase;
    size_t mapsize;
};

// what we know about it, kept between module loads
struct hfr_module
{
    uintptr_t mapbase;
    bool scanned;  // its whole memory was already searched (slow, only as a fallback)
    std::vector<import_slot> slots;
};

/**
 * Hooks the module's imports. Called again on every module load: it costs a read
 * per slot, and it retries a failed write and puts back a hook that the system
 * overwrote when it linked a slot later. Returns how many slots hold their hook.
 **/
size_t hook_module(const pid_t pid, const module_view& mod, const import_hook (&hooks)[kHookedImports], hfr_module& state);
