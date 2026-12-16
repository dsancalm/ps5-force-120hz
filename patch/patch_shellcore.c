#include <sys/types.h>
#include <sys/user.h>
#include <sys/sysctl.h>  // kinfo_proc and stuff
#include <sys/file.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "../shared/file.h"
#include "../shared/debug.h"

#include <sys/mman.h>
#include "../shared/platform_kernel.h"
#include "../shared/dynlib.h"

#include "../shared/memory.h"
#include "../shared/macro.h"
#include "../shared/notify.h"
#include "../shared/lang.h"
#include "../shared/proc_rw.h"

#include "../shared/patch_frame_context.h"
#include "../shared/shellcode_symbol.h"

#include "shellcore_onNewProcess.h"

#include <signal.h>
#include <sys/signal.h>

// set by patchShellcore(): true only when every 120Hz hook was installed
bool g_shellcore_patched = false;
// set by patchShellcore(): SceShellCore already carries a hook from an earlier load
// (120hz-force or ps-patch-system) in this boot, so only a reboot gives a clean state
bool g_shellcore_needs_reboot = false;
// v1.6.3: the console's language, read by main() before SceShellCore is stopped
int g_console_lang = LANG_ID_UNKNOWN;
static bool patch_failed = false;

struct pattern_entry
{
    const char* pattern;
    size_t offset;
};

static void patchAppTimeoutForMonitoredProcs(const dynlib_info* obj, const pid_t pid)
{
#if defined(__PROSPERO__)
    const uintptr_t mapbase = obj->obj.mapbase;
    const size_t mapsize = obj->obj.mapsize;

    uintptr_t timeout_branch = 0;
    char patch_buf[MAX_PATH + 1] = {};
    const char* patten = "83 f8 0b 0f 82 ? ? ? ? 42 8b 44 23 f0";
    const size_t patten_offset = 3;
    gen_backup_path(FUNC_N(0), patten, patten_offset, patch_buf, _countof_1(patch_buf));
    make_backup_buf(sfo_backup, 2);
    const bool is_ptr = false;
    const bool restored = restore_cached_backup(pid, mapbase, mapsize, patch_buf, &sfo_backup, sizeof(sfo_backup), sizeof(sfo_backup.bytes), &timeout_branch, is_ptr) == 1;
    if (restored)
    {
        debugf("timeout_branch cached %lx\n", timeout_branch);
    }
    else
    {
        if (!patch_buf[0] || file_exists(patch_buf) == SUCCESS)
        {
            patch_failed = true;
            return;
        }
        timeout_branch = pid_chunk_scan(pid, mapbase, mapsize, patten, patten_offset);
    }
    debugf("timeout_branch: %lx\n", timeout_branch);
    if (timeout_branch)
    {
        if (!restored)
        {
            if (userland_copyout(pid, timeout_branch, sfo_backup.bytes, sizeof(sfo_backup.bytes)) != 0)
            {
                patch_failed = true;
                return;
            }
            sfo_backup.addr = timeout_branch - mapbase;
            if (write_backup_to_disk(patch_buf, &sfo_backup, sizeof(sfo_backup)) != 0)
            {
                patch_failed = true;
                return;
            }
        }
        static const uint8_t p[] = {0x48, 0xe9};
        if (userland_copyin2(pid, timeout_branch, p, sizeof(p)) != 0)
        {
            debugf("failed to patch timeout_branch\n");
        }
    }
#endif
}


static void patchOnNewProcess(patch_frame_context* frame, const dynlib_info* obj, const pid_t pid)
{
    patchAppTimeoutForMonitoredProcs(obj, pid);
    if (patch_failed)
    {
        return;
    }
    const uintptr_t codebase = frame->frame_start;
    const uintptr_t mapbase = obj->obj.mapbase;
    const size_t mapsize = obj->obj.mapsize;

    static const struct pattern_entry ps5_patterns[] = {
        {"55 48 89 e5 41 57 41 56 41 55 41 54 53 48 83 ec 18 49 89 ? bf 18 00 00 00 49 89 d6 49 89 f5"},              // 4.00 - 10.00
        {"55 48 89 e5 41 57 41 56 41 55 41 54 53 50 49 89 fd bf 18 00 00 00 49 89 d7 49 89 f4 e8 ? ? ? ?"},           // 11.00+
        {"55 48 89 e5 41 57 41 56 41 55 41 54 53 48 83 ec 18 49 89 fd bf 18 00 00 00 49 89 d6 49 89 f4 e8 ? ? ? ?"},  // 12.00+
    };

    const struct pattern_entry* patterns = ps5_patterns;
    const size_t pattern_count = _countof(ps5_patterns);

    uintptr_t original_newproc = 0;
    for (size_t idx = 0; idx < pattern_count; idx++)
    {
        const char* patten = patterns[idx].pattern;
        const size_t patoffset = patterns[idx].offset;

        original_newproc = pid_chunk_scan(pid, mapbase, mapsize, patten, patoffset);
        printf("original_newproc %lx\n", original_newproc);
        if (original_newproc)
        {
            break;
        }
    }

    if (original_newproc)
    {
        printf("codebase %lx\n", codebase);
        if (!codebase || frame->frame_size < sizeof(shellcode))
        {
            notify(__FUNCTION__ ": eh_frame too small (%zu < %zu) nya", (size_t)frame->frame_size, sizeof(shellcode));
            patch_failed = true;
            return;
        }
        char patch_buf[MAX_PATH + 1] = {};
        char hexbuf[32 + 1] = {};
        const size_t patoffset = 0;
        snprintf(hexbuf, _countof_1(hexbuf), "%016lx", original_newproc - mapbase);
        gen_backup_path(FUNC_N(0), hexbuf, patoffset, patch_buf, _countof_1(patch_buf));
        uintptr_t pOriginalNewProc = 0;
        make_backup_buf(OnNewProcPtrBackup, sizeof(pOriginalNewProc));
        const bool is_ptr = true;
        const bool restored = restore_cached_backup(pid, mapbase, mapsize, patch_buf, &OnNewProcPtrBackup, sizeof(OnNewProcPtrBackup), sizeof(OnNewProcPtrBackup.bytes), &pOriginalNewProc, is_ptr) == 1;
        if (restored)
        {
            debugf("pOriginalNewProc cached %lx\n", pOriginalNewProc);
        }
        else
        {
            if (!patch_buf[0] || file_exists(patch_buf) == SUCCESS)
            {
                patch_failed = true;
                return;
            }
            pOriginalNewProc = pid_chunk_scan_data(pid, mapbase, mapsize, &original_newproc, sizeof(original_newproc), patoffset);
        }
        debugf("pOriginalNewProc %lx\n", pOriginalNewProc);
        uint8_t code_copy[sizeof(shellcode)];
        memcpy(code_copy, shellcode, sizeof(shellcode));
        memcpy(code_copy + onNewProcess_original_offset, &original_newproc, sizeof(original_newproc));
        const int64_t lang = g_console_lang;  // v1.6.3: the language of the shellcode's notices
        memcpy(code_copy + shellcode_lang_offset, &lang, sizeof(lang));
        static const struct sym_entry symlist[] =
            {
                sym(sysctl, 0x2001),
                sym(malloc, 0x2),
                sym(free, 0x2),
                sym(sceKernelGetAppInfo, 0x2001),
                sym(puts, 0x2),
                sym(usleep, 0x2001),
                sym(memset, 0x2),
                sym(vsnprintf, 0x2),
                sym(printf, 0x2),
                sym(strlen, 0x2),
                sym(sceKernelSendNotificationRequest, 0x2001),
                sym(perror, 0x2),
                sym(sceKernelGetProcessName, 0x2001),
                sym(socket, 0x2001),
                sym(htons, 0x2001),
                sym(connect, 0x2001),
                sym(close, 0x2001),
                sym(recv, 0x2001),
                sym(send, 0x2001),
                sym(__inet_pton, 0x2001),
                sym(__error, 0x2001),
                sym(strerror, 0x2),
                sym(strncpy, 0x2),
                sym(dynlib_get_obj_member, 0x2001),
            };
        if (write_syms(pid, code_copy, symlist, _countof(symlist)) == 0)
        {
            printf("wrote %ld symbols okay!\n", _countof(symlist));
        }
        else
        {
            patch_failed = true;
            return;
        }
        const size_t nbytes = sizeof(code_copy);
        if (pOriginalNewProc)
        {
            debugf("pOriginalNewProc found okay at %lx\n", pOriginalNewProc);
            if (!restored)
            {
                OnNewProcPtrBackup.addr = original_newproc - mapbase;
                const uintptr_t ptr_off = pOriginalNewProc - mapbase;
                memcpy(OnNewProcPtrBackup.bytes, &ptr_off, sizeof(ptr_off));
                if (write_backup_to_disk(patch_buf, &OnNewProcPtrBackup, sizeof(OnNewProcPtrBackup)) != 0)
                {
                    patch_failed = true;
                    return;
                }
            }
            // v1.6.1: the shellcode first, so onNewProcess is never pointed at an eh_frame without it
            if (userland_copyin(pid, code_copy, codebase, nbytes) != 0)
            {
                notify(__FUNCTION__ ": failed to write the shellcode nya");
                patch_failed = true;
                return;
            }
            const uintptr_t entry_point = codebase + __export_onNewProcess_hook_offset;
            if (userland_copyin(pid, &entry_point, pOriginalNewProc, sizeof(entry_point)) != 0)
            {
                notify(__FUNCTION__ ": failed to write pOriginalNewProc nya");
                patch_failed = true;
                return;
            }
        }
        else
        {
            notify(__FUNCTION__ ": failed to find pOriginalNewProc nya");
            patch_failed = true;
            return;
        }
        // ps5-force-120hz: mount-root and update-check patches removed; this payload only forces 120Hz.
        frame->frame_start += nbytes;
        frame->frame_consumed += nbytes;
        frame->frame_size -= nbytes;
    }
    else
    {
        notify(__FUNCTION__ ": failed to find original_newproc nya");
        patch_failed = true;
        return;
    }
}

/**
 * True (and g_shellcore_needs_reboot set) if the call at call_site already jumps
 * into eh_frame: an earlier load hooked SceShellCore in this boot.
 **/
static bool getappinfo_already_hooked(const pid_t pid, const uintptr_t call_site, const patch_frame_context* frame)
{
    const uintptr_t target = pid_read_call(pid, call_site);
    const uintptr_t frame_end = frame->frame_base + frame->frame_consumed + frame->frame_size;
    if (target >= frame->frame_base && target < frame_end)
    {
        notify("getAppInfoFromDB already hooked (0x%lx in eh_frame): SceShellCore was patched earlier in this boot, reboot needed.", target);
        g_shellcore_needs_reboot = true;
        patch_failed = true;
        return true;
    }
    return false;
}

/**
 * Finds the call to getAppInfoFromDB (from the cache or by pattern) and backs up
 * its original bytes. Returns 0 if it can't be found, or if it already calls
 * into eh_frame: then SceShellCore was hooked by an earlier load in this boot,
 * nothing is written (no cache restore, and no backup, which would store the
 * hook as the original) and g_shellcore_needs_reboot is set. Keeps its old name: FUNC_N(0)
 * is part of the cache file name. The hook itself is hookGetAppInfoSfo().
 **/
static uintptr_t patchGetAppInfoSfo(const patch_frame_context* frame, const dynlib_info* obj, const pid_t pid, bool* out_is_new_fw_ps5)
{
    const uintptr_t mapbase = obj->obj.mapbase;
    const size_t mapsize = obj->obj.mapsize;
    uintptr_t call_to_getappinfo = 0;
    bool is_new_fw_ps5 = false;
    char patch_buf[MAX_PATH + 1] = {};
    make_backup_buf(sfo_backup, 5);
    bool restored = false;

    struct sfo_pattern_entry { const char* pattern; size_t offset; bool four_args; };
    static const struct sfo_pattern_entry ps5_patterns[] = {
        {"e8 ? ? ? ? 48 8b 85 ? ? ? ? 4c 89 ? ? 89 ? 48 8b 70 10 e8 ? ? ? ?", 22, false},             // 3.00-8.60
        {"49 8b 76 10 4c 89 ef 4c 89 e2 e8 ? ? ? ? 85 c0 0f 89", 10, false},                     // 7.xx
        {"48 8b 85 ? ? ? ? 48 8d 75 ? 4c 89 ef 4c 89 ? 48 8b 50 10 e8 ? ? ? ? 41 89 ?", 21, true},   // 9.00-10.60
        {"49 8b 55 10 48 8b bd ? ? ? ? 48 8d 75 ? 4c 89 e1 e8 ? ? ? ? 41 89 c6", 18, true},          // 11.00+
        {"49 8b 55 10 48 8b bd ? ? ? ? 48 8b 8d ? ? ? ? 48 8d 75 ? e8 ? ? ? ? 41 89 c6", 22, true},  // 12.00+
        {"49 8b 76 10 48 8b bd ? ? ? ? 4c 89 e2 e8 ? ? ? ? 85 c0 0f 89 5d 03 00 00", 14, false}, // 1.00-2.70
    };

    const struct sfo_pattern_entry* patterns = ps5_patterns;
    const size_t pattern_count = _countof(ps5_patterns);

    for (size_t idx = 0; idx < pattern_count; idx++)
    {
        const char* patten = patterns[idx].pattern;
        const size_t patten_offset = patterns[idx].offset;

        if (idx > 0)
        {
            // some new firmware, this function chnaged, nyaa
            debugf("couldn't find first call_to_getappinfo, trying (\"%s\" + %ld)!\n", patten, patten_offset);
            memset(patch_buf, 0, sizeof(patch_buf));
            memset(&sfo_backup, 0, sizeof(sfo_backup));
        }

        gen_backup_path(FUNC_N(0), patten, patten_offset, patch_buf, _countof_1(patch_buf));

        // v1.6.8: look at the cached call site before restoring it: the restore
        // would undo an earlier load's hook and hide it
        if (patch_buf[0] && file_exists(patch_buf) == SUCCESS &&
            read_backup_from_disk(patch_buf, &sfo_backup, sizeof(sfo_backup)) == 0 &&
            sfo_backup.addr && sfo_backup.addr < mapsize &&
            getappinfo_already_hooked(pid, mapbase + sfo_backup.addr, frame))
        {
            return 0;
        }

        const bool is_ptr = false;
        restored = restore_cached_backup(pid, mapbase, mapsize, patch_buf, &sfo_backup, sizeof(sfo_backup), sizeof(sfo_backup.bytes), &call_to_getappinfo, is_ptr) == 1;
        if (restored)
        {
            debugf("call_to_getappinfo cached %lx\n", call_to_getappinfo);
        }
        else
        {
            if (!patch_buf[0] || file_exists(patch_buf) == SUCCESS)
            {
                patch_failed = true;
                return 0;
            }
            call_to_getappinfo = pid_chunk_scan(pid, mapbase, mapsize, patten, patten_offset);
        }

        if (call_to_getappinfo)
        {
            is_new_fw_ps5 = patterns[idx].four_args;
            break;
        }
    }

    printf("call_to_getappinfo: %lx is_new_fw_ps5 %d\n", call_to_getappinfo, is_new_fw_ps5);

    if (!call_to_getappinfo)
    {
        notify("failed to find getAppInfoFromDB, patching of runtime sfo will not be possible.");
        patch_failed = true;
        return 0;
    }
    if (getappinfo_already_hooked(pid, call_to_getappinfo, frame))
    {
        return 0;
    }
    if (!restored)
    {
        if (userland_copyout(pid, call_to_getappinfo, sfo_backup.bytes, sizeof(sfo_backup.bytes)) != 0)
        {
            patch_failed = true;
            return 0;
        }
        sfo_backup.addr = call_to_getappinfo - mapbase;
        if (write_backup_to_disk(patch_buf, &sfo_backup, sizeof(sfo_backup)) != 0)
        {
            patch_failed = true;
            return 0;
        }
    }
    *out_is_new_fw_ps5 = is_new_fw_ps5;
    return call_to_getappinfo;
}

static void hookGetAppInfoSfo(patch_frame_context* frame, const pid_t pid, const uintptr_t call_to_getappinfo, const bool is_new_fw_ps5)
{
    const uintptr_t original_func = pid_read_call(pid, call_to_getappinfo);
    const uintptr_t frame_end = frame->frame_base + frame->frame_consumed + frame->frame_size;
    if (!frame->frame_base || !original_func || (original_func >= frame->frame_base && original_func < frame_end))
    {
        notify("invalid original getAppInfoFromDB target 0x%lx, aborting hook.", original_func);
        patch_failed = true;
        return;
    }
    const uintptr_t export_offset = frame->frame_base + (is_new_fw_ps5 ? __export_PS5_GetAppInfoHook2_offset : __export_PS5_GetAppInfoHook_offset);
    if (pid_write_call(pid, frame->frame_base + __export_GetAppInfoHook_offset, original_func, true) != 0 ||
        pid_write_call(pid, call_to_getappinfo, export_offset, false) != 0)
    {
        notify("failed to write getAppInfoFromDB hook.");
        patch_failed = true;
        return;
    }
    // no need to modify frame
}

void patchShellcore(const pid_t pid)
{
    debugf("shellcore pid %d\n", pid);
    patch_failed = false;
    g_shellcore_patched = false;
    g_shellcore_needs_reboot = false;
    int stop_r = 0;
    func_ret(stop_r = kill(pid, SIGSTOP));
    if (stop_r != 0)
    {
        return;
    }
    dynlib_obj_t temp_obj = {};
    const int r = kernel_dynlib_obj(pid, 0, &temp_obj);
    const uintptr_t start = temp_obj.mapbase;
    const uint64_t start_size = temp_obj.mapsize;

    debugf("ret %d start %lx size %ld bytes\n", r, start, start_size);
    const bool shellcore_okay = r == 0 && start && start_size;
    bool mprot_okay = false;
    if (shellcore_okay)
    {
        int prot = 0;
        int mprot_r = 0;
        func_ret(prot = kernel_get_vmem_protection(pid, start, start_size));
        debugf("before prot %d\n", prot);
        func_ret(mprot_r = kernel_mprotect(pid, start, start_size, PROT_READ | PROT_EXEC | PROT_WRITE));
        func_ret(prot = kernel_get_vmem_protection(pid, start, start_size));
        debugf("after prot %d\n", prot);
        mprot_okay = mprot_r == 0;
    }

    if (shellcore_okay && mprot_okay)
    {
        dynlib_info obj = {.obj = temp_obj};
        const uintptr_t fb = obj.obj.eh_frame;
        const uintptr_t fs = obj.obj.eh_frame_size;
        patch_frame_context f = {.frame_base = fb, .frame_start = fb, .frame_size = fs};
        // first, before any hook is written: a call that already jumps into
        // eh_frame means an earlier load hooked SceShellCore in this boot
        bool is_new_fw_ps5 = false;
        const uintptr_t call_to_getappinfo = patchGetAppInfoSfo(&f, &obj, pid, &is_new_fw_ps5);
        if (!patch_failed)
        {
            patchOnNewProcess(&f, &obj, pid);
        }
        // v1.6.1: the GetAppInfo hook lives in the shellcode patchOnNewProcess writes; without it the call would jump into eh_frame
        if (!patch_failed)
        {
            hookGetAppInfoSfo(&f, pid, call_to_getappinfo, is_new_fw_ps5);
        }
    }
    g_shellcore_patched = shellcore_okay && mprot_okay && !patch_failed;
    func_ret(kill(pid, SIGCONT));
}
