#include "proc_rw.h"
#include "macro.h"

#include "../shared/platform_mdbg.h"
#include "../shared/platform_kernel.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int userland_copyout_(pid_t pid, intptr_t addr, void* buf, size_t len, const char* user)
{
    // mdbg copyout also works on 8.20+, where it is not patched
    const int r = mdbg_copyout(pid, addr, buf, len);
    if (0 && r == 0)
    {
        printf("%s: copied out okay from %s\n", __FUNCSIG__, user);
    }
    return r;
}

#if defined(__PROSPERO__)
static unsigned int get_fw_version(void)
{
    static int cache_fw_version = 0;
    if (cache_fw_version == 0)
    {
        cache_fw_version = kernel_get_fw_version() >> 16;
    }
    return cache_fw_version;
}
#endif

int userland_copyin_(pid_t pid, const void* buf, intptr_t addr, size_t len, const char* user)
{
#if defined(__PROSPERO__)
    // mdbg copyin works up to 8.20
    if (get_fw_version() <= 0x820)
    {
        const int r = mdbg_copyin(pid, buf, addr, len);
        if (0 && r == 0)
        {
            printf("%s: copied in okay from %s\n", __FUNCSIG__, user);
        }
        return r;
    }
    // 14.42 is the newest firmware the pinned SDK has offsets for. Above it, it fails instead of patching.
    if (get_fw_version() > 0x1442)
    {
        return -1;
    }
    // makes sure that the target has the address faulted in
    void* tmp = malloc(len);
    if (tmp == NULL)
    {
        return -1;
    }

    int res = userland_copyout(pid, addr, tmp, len);

    // Each call writes one 4 KiB page at most, because past a page boundary the SDK's
    // fallback (crt/kernel_procio.c) wrote beyond len until its commit 1af8c2c.
    for (size_t i = 0, chk = 0; res == 0 && i < len; i += chk)
    {
        chk = 0x1000 - ((addr + i) & 0xfff);
        if (len - i < chk)
        {
            chk = len - i;
        }
        res = kernel_proc_copyin(pid, (const char*)buf + i, addr + i, chk);
    }
    // The SDK tries mdbg first and trusts its return value, which doesn't say how much
    // was written, so the data is read back.
    if (res == 0)
    {
        res = userland_copyout(pid, addr, tmp, len) || memcmp(tmp, buf, len);
    }
    free(tmp);
    return res ? -1 : 0;
#endif
}

int userland_setchar_(int pid, unsigned long addr, char val, const char* user)
{
    return userland_copyin_(pid, &val, addr, sizeof(val), user);
}

int userland_setshort_(int pid, unsigned long addr, short val, const char* user)
{
    return userland_copyin_(pid, &val, addr, sizeof(val), user);
}

int userland_setint_(int pid, unsigned long addr, int val, const char* user)
{
    return userland_copyin_(pid, &val, addr, sizeof(val), user);
}

int userland_setlong_(int pid, unsigned long addr, long val, const char* user)
{
    return userland_copyin_(pid, &val, addr, sizeof(val), user);
}

long userland_getlong_(int pid, unsigned long addr, const char* user)
{
    long val = 0;
    userland_copyout_(pid, addr, &val, sizeof(val), user);
    return val;
}

int userland_getint_(int pid, unsigned long addr, const char* user)
{
    int val = 0;
    userland_copyout_(pid, addr, &val, sizeof(val), user);
    return val;
}

short userland_getshort_(int pid, unsigned long addr, const char* user)
{
    short val = 0;
    userland_copyout_(pid, addr, &val, sizeof(val), user);
    return val;
}

char userland_getchar_(int pid, unsigned long addr, const char* user)
{
    char val = 0;
    userland_copyout_(pid, addr, &val, sizeof(val), user);
    return val;
}
