#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/mman.h>

#include "../shared/platform_kernel.h"

#include "../shared/dynlib.h"
#include "../shared/debug.h"
#include "../shared/server_data.h"
#include "../shared/app_metadata.h"
#include "../shared/macro.h"
#include "../shared/memory.h"

#include "../shared/proc_rw.h"
#include "../shared/notify.h"

#include "../shared/patch_frame_context.h"
#include "../shared/shellcode_symbol.h"

extern pid_t g_pid;

#include "usermode_prx_load.h"

// the hook's lock xadd on the handshake must not be a split lock (see build_usercode in host/shellcode_gen.cpp)
static_assert(__export_handshake_offset % 4 == 0, "__export_handshake must be 4-byte aligned");

void patch_prx_load_for_signal(patch_frame_context& ctx, const client_data& read_client)
{
    dump_dynlib_obj(&ctx.frame_info.obj);
    if (!ctx.frame_start || ctx.frame_size < sizeof(shellcode))
    {
        printf("module-load hook: eh_frame too small (%zu < %zu)\n", (size_t)ctx.frame_size, sizeof(shellcode));
        return;
    }
    {
        uintptr_t start = ctx.frame_info.obj.mapbase, start_size = ctx.frame_info.obj.mapsize;
        int pid = read_client.clientPid;
        int prot = 0;
        int mprot_r = 0;
        func_ret(prot = kernel_get_vmem_protection(pid, start, start_size));
        debugf("before prot %d\n", prot);
        func_ret(mprot_r = kernel_mprotect(pid, start, start_size, PROT_READ | PROT_EXEC | PROT_WRITE));
        func_ret(prot = kernel_get_vmem_protection(pid, start, start_size));
        debugf("after prot %d\n", prot);
        if (mprot_r != 0)
        {
            return;
        }
    }
    const uintptr_t post_prx_load_append_module_call = pid_chunk_scan(read_client.clientPid, ctx.frame_info.obj.mapbase, ctx.frame_info.obj.mapsize, "48 c7 c0 52 02 00 00 49 89 ca 0f 05", 0);
    printf("post_prx_load_append_module_call %lx\n", post_prx_load_append_module_call);
    if (post_prx_load_append_module_call)
    {
        const uintptr_t codebase = ctx.frame_start;
        uint8_t code_copy[sizeof(shellcode)];
        memcpy(code_copy, shellcode, sizeof(shellcode));
        const uintptr_t original_newproc = post_prx_load_append_module_call;
        const size_t pid_big = g_pid;
        memcpy(code_copy + payload_pid_offset, &pid_big, sizeof(pid_big));
        static const struct sym_entry symlist[] = {
            sym(kill, 0x2001),
            sym(usleep, 0x2001),
        };
        if (write_syms(read_client.clientPid, code_copy, symlist, _countof(symlist)) == 0)
        {
            printf("wrote %ld symbols okay!\n", _countof(symlist));
        }
        else
        {
            return;
        }

        // v1.6.1: no jmp into eh_frame without the shellcode there
        if (userland_copyin(read_client.clientPid, code_copy, codebase, sizeof(code_copy)) != 0)
        {
            printf("failed to write the module-load hook\n");
            return;
        }
        const bool use_jmp = true;
        // write the trampoline jump back before diverting the original call site
        if (pid_write_call(read_client.clientPid, codebase + __export_post_prx_load_append_module_offset + 10, original_newproc + 7, use_jmp) != 0 ||
            pid_write_call(read_client.clientPid, original_newproc, codebase + __export_post_prx_load_append_module_hook_offset, use_jmp) != 0)
        {
            printf("failed to patch module-load jump\n");
            return;
        }
        const size_t nbytes = sizeof(code_copy);
        ctx.frame_consumed += nbytes;
        ctx.frame_start += nbytes;
        ctx.frame_size -= nbytes;
    }
}

/**
 * Address of the hook's handshake block (__export_handshake), given the eh_frame it was installed at.
 **/
uintptr_t hook_handshake_addr(const uintptr_t codebase)
{
    return codebase + __export_handshake_offset;
}
