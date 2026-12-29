#pragma once
// replacement for the SDK header, with only what the tested files use
#include <stddef.h>
#include <stdint.h>
#include <sys/cdefs.h>
#include <sys/types.h>

__BEGIN_DECLS
uint32_t kernel_get_fw_version(void);
int kernel_get_vmem_protection(pid_t pid, intptr_t addr, size_t len);
int kernel_mprotect(pid_t pid, intptr_t addr, size_t len, int prot);
int kernel_proc_copyin(pid_t pid, const void* buf, intptr_t addr, size_t len);
__END_DECLS
