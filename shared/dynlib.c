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

int kernel_dynlib_info_list(const int pid, dynlib_info* out, const unsigned long max_count)
{
    unsigned long kproc;
    unsigned long kaddr;
    int count = 0;

    if (!(kproc = kernel_get_proc(pid)))
    {
        return -__LINE__;
    }

    if (kernel_copyout(kproc + offset_proc(), &kaddr, sizeof(kaddr)) < 0 || !kaddr)
    {
        return -__LINE__;
    }

    // the list head and each module start with the address of the next module
    if (kernel_copyout(kaddr, &kaddr, sizeof(kaddr)) < 0)
    {
        return -__LINE__;
    }
    while (kaddr && (unsigned long)count < max_count)
    {
        dynlib_info* const info = &out[count];
        if (kernel_copyout(kaddr, &info->obj, sizeof(info->obj)) < 0)
        {
            return -__LINE__;
        }
        kaddr = info->obj.next;
        if (!info->obj.path || kernel_copyout(info->obj.path, info->path, sizeof(info->path)) < 0)
        {
            continue;  // without a path it is skipped, like a module on which kernel_dynlib_info2() fails
        }
        info->path[_countof_1(info->path)] = '\0';
        info->name[0] = '\0';
        count++;
    }

    return count;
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
