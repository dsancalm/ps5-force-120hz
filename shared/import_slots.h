#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/cdefs.h>

/**
 * v2.0.0: where a module keeps the address of a function it imports, read from
 * its import table instead of searching the whole module for that address.
 **/
struct import_slot
{
    uintptr_t addr;  // the 8-byte slot in the process
    size_t which;    // index in the nids[] given to import_slots_find()
};

__BEGIN_DECLS
/**
 * Fills out with the slots of the module (its dynlib_obj_t's dynsec, mapbase and
 * mapsize) that import any of the nids (11 characters each, see nid_encode()).
 * Returns how many, 0 if the module imports none of them, or -1 if its tables
 * can't be read or don't make sense: then nothing is known about its imports.
 **/
int import_slots_find(const unsigned long dynsec, const uintptr_t mapbase, const size_t mapsize, const char* const* nids, const size_t nnids, struct import_slot* out, const size_t max);

/**
 * True if slot can be pointed at a hook: it holds target (the imported function),
 * or it is still lazy, holding the address right after the module's own
 * "jmp [slot]". Anything else (not linked yet, someone else's hook) is left alone.
 **/
bool import_slot_ready(const int pid, const uintptr_t slot, const uintptr_t value, const uintptr_t target);
__END_DECLS
