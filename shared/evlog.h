#pragma once

#include <sys/cdefs.h>

#include "path.h"

#define EVLOG_PATH BACKUP_DATA_PATCH_PATH "/120hz-force.log"

__BEGIN_DECLS
/**
 * Appends a timestamped line to EVLOG_PATH and prints it.
 * The file is opened and closed on every call, so that lines survive rest mode and
 * crashes, and it is truncated once it grows past ~256 KB.
 * The release build (FORCE120HZ_RELEASE) only prints the line and never touches the file.
 **/
void evlog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
__END_DECLS
