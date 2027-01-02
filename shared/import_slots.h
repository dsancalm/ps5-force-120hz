#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/cdefs.h>

/**
 * v2.0.0: slot where a module keeps the address of a function that it imports. It is
 * read from the import table instead of searching the whole module for that address.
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
 * Returns how many there are, 0 if the module imports none of them, or a negative
 * value (-__LINE__, also in the log) if its tables can't be read or are not valid, in
 * which case its imports are unknown.
 **/
int import_slots_find(const unsigned long dynsec, const uintptr_t mapbase, const size_t mapsize, const char* const* nids, const size_t nnids, struct import_slot* out, const size_t max);

/**
 * Fallback without the import table: fills out with every 8-byte slot of the module's
 * memory that holds one of the targets (the imported functions, which can't be 0).
 * Returns how many there are, or a negative value if there is no memory for it.
 **/
int import_slots_scan(const int pid, const uintptr_t mapbase, const size_t mapsize, const uintptr_t* targets, const size_t ntargets, struct import_slot* out, const size_t max);

/**
 * Returns true if slot can be pointed at a hook: it holds target (the imported
 * function), or it is still lazy and holds the address right after the module's own
 * "jmp [slot]". Any other value (not linked yet, someone else's hook) is left alone.
 **/
bool import_slot_ready(const int pid, const uintptr_t slot, const uintptr_t value, const uintptr_t target);
__END_DECLS
