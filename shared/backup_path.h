#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/cdefs.h>

#define BACKUP_VER 22761             // not random nya, 22761 does mean something.
#define UPDATE_NUM (128 * 1024)      // base num
#define UPDATE_VER (UPDATE_NUM + 2)  // bumped after fixing pattern offset & bn hashing

__BEGIN_DECLS
/**
 * Formats the cache filename for a patched SceShellCore offset into buf.
 * Kept free of PS5-only headers so host tests can verify it directly.
 **/
void format_backup_path(const uint32_t fw, const char* file, const char* pattn, const size_t pattn_offset, char* buf, const size_t len);
__END_DECLS
