#pragma once
// replacement for the SDK header, with only what shared/proc_rw.c uses
#include <stddef.h>
#include <stdint.h>
#include <sys/cdefs.h>
#include <sys/types.h>

__BEGIN_DECLS
uint32_t kernel_get_fw_version(void);
int kernel_proc_copyin(pid_t pid, const void* buf, intptr_t addr, size_t len);
__END_DECLS
