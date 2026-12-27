#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/cdefs.h>

#define BACKUP_VER 22761             // not a random value, 22761 has a meaning
#define UPDATE_NUM (128 * 1024)      // base number
#define UPDATE_VER (UPDATE_NUM + 2)  // increased after fixing the pattern offset and bn hashing

__BEGIN_DECLS
/**
 * Writes to buf the cache filename of a patched SceShellCore offset.
 * It uses no PS5-only headers, so that host tests can verify it directly.
 **/
void format_backup_path(const uint32_t fw, const char* file, const char* pattn, const size_t pattn_offset, char* buf, const size_t len);
__END_DECLS
