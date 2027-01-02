#include "../../shared/macro.h"
#include "../../shared/notify.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../../shared/stringid.hpp"
#include "../../shared/shellcore_attr.h"
#include "../../shared/ps4_title.h"

extern "C" int __export_GetAppInfoHook(const char* title_id, const void* param_2, const void* param_3, const void* param_4 = 0);

static bool disable_debug_print = true;

#define dprintf(...) (disable_debug_print ? (void)0 : (void)printf(__VA_ARGS__))

extern "C" uint32_t shellcode_fw();  // value stub in the prelude, written by patch.elf

static uintptr_t get_ps5_attr()
{
    const uint32_t fw = shellcode_fw() >> 16;
    if (!fw)
    {
        return 0;
    }
    switch (fw)
    {
        case 0x100 ... 0x114:
        {
            return 0x21c;
        }
        case 0x200 ... 0x1060:
        {
            return 0x26c;
        }
        case 0x1100 ... 0x1270:
        {
            return 0x1f4;
        }
        // 13.00 or newer
        default:
        {
            return 0x214;
        }
    }
}

static void enableHFR(const char* title_id, ATTRIBUTE3& a3)
{
    // v1.5: PS4 titles keep their attributes unchanged
    if (is_ps4_title_id(title_id))
    {
        dprintf("(%s) PS4 title, HFR/VRR left untouched\n", title_id);
        return;
    }
    dprintf("before (%s) pInfo->ps5.ATTRIBUTE3.all 0x%08x\n", title_id, a3.v);
    dprintf("before (%s) pInfo->ps5.ATTRIBUTE3.kHFR %d\n", title_id, a3.kHFR);
    dprintf("before (%s) pInfo->ps5.ATTRIBUTE3.kVRR %d\n", title_id, a3.kVRR);
    a3.kHFR = true;
    // The system rejects a game with both VRR types, so a game with type B (Ghost of Yotei,
    // PPSA26344) keeps only its own (from ps-patch-system PR 61).
    if (!a3.kVRRTypeB)
    {
        a3.kVRR = true;
    }
    dprintf("after (%s) pInfo->ps5.ATTRIBUTE3.kHFR %d\n", title_id, a3.kHFR);
    dprintf("after (%s) pInfo->ps5.ATTRIBUTE3.kVRR %d\n", title_id, a3.kVRR);
    dprintf("after (%s) pInfo->ps5.ATTRIBUTE3.all 0x%08x\n", title_id, a3.v);
}

extern "C"
{
int __export_PS5_GetAppInfoHook(const char* title_id, const void* param_2, uintptr_t pInfo)
{
    printf(FILE_FUNC_LINE ": (%p,%p,%lx)\n", title_id, param_2, pInfo);
    const int r = __export_GetAppInfoHook(title_id, param_2, (void*)pInfo);
    if (r < 0 || !pInfo || !title_id)
    {
        return r;
    }
    const uintptr_t attr_off = get_ps5_attr();
    if (!attr_off)
    {
        return r;
    }
    attr* attr_f = (attr*)(pInfo + attr_off);
    enableHFR(title_id, attr_f->ATTRIBUTE3);
    return r;
}
int __export_PS5_GetAppInfoHook2(const char* title_id, const void* param_2, const void* param_3, uintptr_t pInfo)
{
    printf(FILE_FUNC_LINE ": (%p,%p,%p,%lx)\n", title_id, param_2, param_3, pInfo);
    const int r = __export_GetAppInfoHook(title_id, param_2, param_3, (void*)pInfo);
    if (r < 0 || !pInfo || !title_id)
    {
        return r;
    }
    const uintptr_t attr_off = get_ps5_attr();
    if (!attr_off)
    {
        return r;
    }
    attr* attr_f = (attr*)(pInfo + attr_off);
    enableHFR(title_id, attr_f->ATTRIBUTE3);
    return r;
}
}
