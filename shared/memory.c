#include <sys/types.h>
#include <sys/user.h>
#include <sys/sysctl.h>

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "../shared/file.h"
#include "../shared/path.h"
#include "../shared/debug.h"
#include "../shared/macro.h"
#include "../shared/proc_rw.h"
#include "../shared/stringid.h"
#include "memory.h"

#define BACKUP_VER 22761             // not random nya, 22761 does mean something.
#define UPDATE_NUM (128 * 1024)      // base num
#define UPDATE_VER (UPDATE_NUM + 1)  // version num, change to invalidate cache

static int isprint(int c)
{
    return ((unsigned)c - 0x20) < 0x5f;
}

void hex_dump(const void* data, const size_t size, const uintptr_t real)
{
#define kMaxBytesPrint 16
#define kMaxFormatChars " xx | ..\n"  // hex bytes and ascii
    const unsigned char* p = (const unsigned char*)data;
    for (uintptr_t i = 0; i < size; i += kMaxBytesPrint)
    {
        char buf[(_countof(kMaxFormatChars) * kMaxBytesPrint) + 1] = {0};
        char* cur = buf;
        char* end = buf + _countof_1(buf);
        cur += snprintf(cur, end - cur, "0x%016lx[+0x%04lx]:  ", real + i, i);
        for (uintptr_t j = 0; j < kMaxBytesPrint; j++)
        {
            if (i + j < size)
            {
                cur += snprintf(cur, end - cur, "%02x ", p[i + j]);
            }
            else
            {
                cur += snprintf(cur, end - cur, "   ");
            }
        }
        cur += snprintf(cur, end - cur, " |");
        for (uintptr_t j = 0; j < kMaxBytesPrint && i + j < size; j++)
        {
            if (cur < end)
            {
                *cur++ = isprint(p[i + j]) ? (char)p[i + j] : '.';
            }
        }
        cur += snprintf(cur, end - cur, "|");
        puts(buf);
    }
#undef kMaxBytesPrint
#undef kMaxFormatChars
}

int32_t pid_write_call_(const pid_t pid, const uintptr_t addr, const uintptr_t dest, const bool jmp, const char* user)
{
    const int64_t diff = (int64_t)dest - (int64_t)addr - 5;
    if (diff < INT32_MIN || diff > INT32_MAX)
    {
        printf("%s: %s target %lx out of 32-bit range from %lx\n", user, jmp ? "jmp" : "call", dest, addr);
        return -1;
    }
    const int32_t offset = (int32_t)diff;
    uint8_t insn[5];
    insn[0] = !jmp ? 0xe8 : 0xe9;
    memcpy(insn + 1, &offset, sizeof(offset));
    const int r = userland_copyin_(pid, insn, addr, sizeof(insn), user);
    if (r != 0)
    {
        printf("%s: failed to write %s from %lx to %lx (%d)\n", user, jmp ? "jmp" : "call", addr, dest, r);
        return r;
    }
    printf("%s: write %s from %lx to %lx\n", user, jmp ? "jmp" : "call", addr, dest);
    return 0;
}

uintptr_t pid_read_call_(const pid_t pid, const uintptr_t addr, const char* user)
{
    uint8_t insn[5] = {};
    if (userland_copyout_(pid, addr, insn, sizeof(insn), user) != 0)
    {
        return 0;
    }
    if (insn[0] != 0xe8 && insn[0] != 0xe9)
    {
        return 0;
    }
    int32_t r = 0;
    memcpy(&r, insn + 1, sizeof(r));
    if (r)
    {
        return addr + (uintptr_t)(intptr_t)r + 5;
    }
    return 0;
}

// https://github.com/sleirsgoevy/ps4-hamachi/blob/d41f328fb587cc17e567845ed314f89a2255976c/app/app/getfw.c#L6
int dynlib_get_obj_member(const uint32_t module_id, const size_t which, void** out);

int get_firmware_version_from_disk(uint32_t* out)
{
    static uint32_t cached = 0;
    if (!cached)
    {
        void* sce_proc_param = 0;
        int r = 0;
        const uint32_t libkernel_sys = 0x1;
        perror_on_non_zero(r = dynlib_get_obj_member(libkernel_sys, 8, &sce_proc_param), r);
        if (r || !sce_proc_param)
        {
            return -__LINE__;
        }
        const uint32_t* spp = sce_proc_param;
// on ps5, 4 is ps4 ver, 5 is ps5 ver
#if defined(__ORBIS__)
        const size_t fw_idx = 4;
#elif defined(__PROSPERO__)
        const size_t fw_idx = 5;
#endif
        *out = cached = spp[fw_idx];
        return 0;
    }
    else
    {
        *out = cached;
        return 0;
    }
    return -__LINE__;
}

static void make_backup_path(void)
{
    mkdirs(BACKUP_DATA_PATCH_PATH "/");
}

void gen_backup_path(const char* file, const char* pattn, const size_t pattn_offset, char* buf, const size_t len)
{
    make_backup_path();
    static uint32_t fw = 0;
    int r = 0;
    if (!fw)
    {
        func_ret(r = get_firmware_version_from_disk(&fw));
    }
    if (r == 0)
    {
        char pattern_buf[1024 + 1] = {};
        snprintf(pattern_buf, _countof_1(pattern_buf), "%s:%ld", pattn, pattn_offset);
        static StringId bn = 0xff;
        bn = bn != 0xff ?: stringid_l("BACKUP_VER: " dstr(BACKUP_VER), -1);
        const StringId fn = stringid_l(pattn, -1) ^ stringid_l(file, -1) ^ bn;
        snprintf(buf, len, BACKUP_DATA_PATCH_PATH "/fw_0x%08x_0x%08x_v%d_u%d.bin", fw, fn, BACKUP_VER, UPDATE_VER);
    }
}

int write_backup_to_disk_(const char* path, const void* data, const size_t len, const char* user)
{
    return write_file(path, data, len);
}

int read_backup_from_disk_(const char* path, void* data, const size_t len, const char* user)
{
    return read_file(path, data, len);
}

int restore_cached_backup_(const pid_t pid, const uintptr_t mapbase, const char* patch_buf, void* backup, const size_t backup_size, const size_t backup_bytes_size, uintptr_t* out_addr, const bool is_ptr, const char* user)
{
    if (file_exists(patch_buf) != SUCCESS)
    {
        return -__LINE__;
    }
    int r = 0;
    func_ret(r = read_backup_from_disk_(patch_buf, backup, backup_size, user));
    printf("read %s for %s = %d\n", patch_buf, user, r);
    if (r == 0)
    {
        uintptr_t* pBackup = backup;
        if (!pBackup[0])
        {
            return -__LINE__;
        }
        pBackup[0] += mapbase;
        pBackup[1] += is_ptr ? mapbase : 0;
        *out_addr = pBackup[is_ptr ? 1 : 0];
        if (is_ptr)
        {
            printf("base pBackup[0]: %lx\n", pBackup[0] - mapbase);
            printf("base pBackup[1]: %lx\n", pBackup[1] - mapbase);

            printf("absolute pBackup[0]: %lx\n", pBackup[0]);
            printf("absolute pBackup[1]: %lx\n", pBackup[1]);
            func_ret(userland_copyin(pid, &pBackup[0], pBackup[1], sizeof(pBackup[0])));
            // func_ret(userland_copyin(pid, &pBackup[1], pBackup[0], sizeof(pBackup[1])));
        }
        else
        {
            const uint8_t* bytes = (const uint8_t*)backup + sizeof(uintptr_t);
            printf("bytes size %ld\n", backup_bytes_size);
            hex_dump(bytes, backup_bytes_size, 0);
            func_ret(userland_copyin(pid, bytes, pBackup[0], backup_bytes_size));
        }
        return 1;
    }
    return -__LINE__;
}
