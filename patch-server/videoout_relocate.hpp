#pragma once

#include <stddef.h>
#include <stdint.h>

// A missing import is normal; an unresolved symbol or incomplete scan is not.
bool relocate_videoout_import(int pid, uintptr_t mapbase, size_t mapsize,
                              uintptr_t original, uintptr_t hook);
