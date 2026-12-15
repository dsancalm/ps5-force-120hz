#include "dynlib.h"
#include "macro.h"
#include <stdio.h>
#include <string.h>
#include "memory.h"
#include "proc.h"

static size_t offset_proc(void)
{
#if defined(__PROSPERO__)
    return 0x3e8;
#else
#error "not support"
#endif
}

int kernel_dynlib_handle_list(const int pid, unsigned int* handles_out, const unsigned long max_count)
{
    unsigned long kproc;
    unsigned long kaddr;
    long temphandle;
    unsigned int count = 0;

    if (!(kproc = kernel_get_proc(pid)))
    {
        return -__LINE__;
    }

    if (kernel_copyout(kproc + offset_proc(), &kaddr, sizeof(kaddr)) < 0 || !kaddr)
    {
        return -__LINE__;
    }

    do
    {
        if (kernel_copyout(kaddr, &kaddr, sizeof(kaddr)) < 0)
        {
            return -__LINE__;
        }
        if (!kaddr)
        {
            break;
        }
        if (kernel_copyout(kaddr + __builtin_offsetof(dynlib_obj_t, handle),
                           &temphandle,
                           sizeof(temphandle)) < 0)
        {
            return -__LINE__;
        }

        if (count < max_count)
        {
            handles_out[count++] = (unsigned int)temphandle;
        }
        else
        {
            break;
        }

    } while (1);

    return (int)count;
}

int kernel_dynlib_info2(const int pid, const unsigned int handle, dynlib_info* info)
{
    unsigned long kproc;
    unsigned long kaddr;
    unsigned long kpath;
    long temphandle;

    if (!(kproc = kernel_get_proc(pid)))
    {
        return -__LINE__;
    }

    if (kernel_copyout(kproc + offset_proc(), &kaddr, sizeof(kaddr)) < 0 || !kaddr)
    {
        return -__LINE__;
    }

    do
    {
        if (kernel_copyout(kaddr, &kaddr, sizeof(kaddr)) < 0)
        {
            return -__LINE__;
        }
        if (!kaddr)
        {
            return -__LINE__;
        }
        if (kernel_copyout(kaddr + __builtin_offsetof(dynlib_obj_t, handle),
                           &temphandle,
                           sizeof(temphandle)) < 0)
        {
            return -__LINE__;
        }

        if ((unsigned int)temphandle != handle)
        {
            continue;
        }

        if (kernel_copyout(kaddr, &info->obj, sizeof(info->obj)) < 0)
        {
            return -__LINE__;
        }

        if (kernel_copyout(kaddr + __builtin_offsetof(dynlib_obj_t, path),
                           &kpath,
                           sizeof(kpath)) < 0)
        {
            return -__LINE__;
        }
        if (!kpath || kernel_copyout(kpath, info->path, sizeof(info->path)) < 0)
        {
            memset(info->path, 0, sizeof(info->path));
            return -__LINE__;
        }
        info->path[_countof_1(info->path)] = '\0';
        if (sys_thr_get_name(pid, info->name))
        {
            memset(info->name, 0, sizeof(info->name));
            perror("sys_thr_get_name");
            return -__LINE__;
        }
        info->name[_countof_1(info->name)] = '\0';

        return 0;

    } while (1);
    return -__LINE__;
}
