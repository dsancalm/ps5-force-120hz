#include "proc_rw.h"
#include "macro.h"

#include "../shared/platform_mdbg.h"
#include "../shared/platform_kernel.h"
#include <stdlib.h>
#include <stdio.h>

int userland_copyout_(pid_t pid, intptr_t addr, void* buf, size_t len, const char* user)
{
    // unpatched on 8.20+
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
    // not checked on anything newer than 13.60: fail instead of patching it
    if (get_fw_version() > 0x1360)
    {
        return -1;
    }
    // make sure the target has the addr faulted in
    void* tmp = malloc(len);
    if (tmp == NULL)
    {
        return -1;
    }

    int res = userland_copyout(pid, addr, tmp, len);
    free(tmp);
    if (res)
    {
        return -1;
    }

    // one 4 KiB page per call: past a page boundary, the SDK's fallback
    // (crt/kernel_procio.c at 6dfb63e) writes beyond len
    const unsigned char* src = buf;
    while (len)
    {
        size_t chk = 0x1000 - (addr & 0xfff);
        if (len < chk)
        {
            chk = len;
        }
        if (kernel_proc_copyin(pid, src, addr, chk))
        {
            return -1;
        }
        src += chk;
        addr += chk;
        len -= chk;
    }
    return 0;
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
