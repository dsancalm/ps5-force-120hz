#include "server_120hz_patch.hpp"
#include "../shared/memory.h"
#include "../shared/proc_rw.h"
#include "../shared/notify.h"
#include "../shared/lang.h"

#if defined(__PROSPERO__)
namespace patch_120hz
{
#include "videoout_120hz.h"
const uintptr_t g_120hz_on_offset = __export_g_120hz_on_offset;
}  // namespace patch_120hz

static void relocate_symbol_to_hook_(const int pid, const uintptr_t dst, const char* symbol, const uintptr_t symbol_addr, const dynlib_info& scan_mod)
{
    if (!symbol_addr)
    {
        return;
    }
    // this is gonna hurt, nyaaa
    const uintptr_t source_sym = pid_chunk_scan_data(pid, scan_mod.obj.mapbase, scan_mod.obj.mapsize, &symbol_addr, sizeof(symbol_addr), 0);
    printf("module %s source_sym 0x%lx for %s\n", scan_mod.path, source_sym, symbol);
    if (source_sym)
    {
        if (userland_copyin(pid, &dst, source_sym, sizeof(dst)) != 0)
        {
            printf("failed to relocate %s at 0x%lx in %s\n", symbol, source_sym, scan_mod.path);
        }
    }
}

void patch_120hz::patch_120hz_context::apply_videoout_hooks_for_module(const dynlib_info& scan_mod, const uintptr_t open_addr, const uintptr_t regbuf_addr) const
{
    relocate_symbol_to_hook_(m_pid, codebase + sym_hook(sceVideoOutOpen), "sceVideoOutOpen", open_addr, scan_mod);
    relocate_symbol_to_hook_(m_pid, codebase + sym_hook(sceVideoOutRegisterBuffers), "sceVideoOutRegisterBuffers", regbuf_addr, scan_mod);
}

void patch_120hz::patch_120hz_context::apply_videoout_hooks()
{
    notify(__FUNCSIG__ ": searching for functions, this will take sometime...");
    const uintptr_t open_addr = kernel_dynlib_dlsym(m_pid, m_vo_handle, "sceVideoOutOpen");
    const uintptr_t regbuf_addr = kernel_dynlib_dlsym(m_pid, m_vo_handle, "sceVideoOutRegisterBuffers");
    if (!open_addr)
    {
        printf("can't find symbol sceVideoOutOpen with handle 0x%08x\n", m_vo_handle);
    }
    if (!regbuf_addr)
    {
        printf("can't find symbol sceVideoOutRegisterBuffers with handle 0x%08x\n", m_vo_handle);
    }
    if (!open_addr && !regbuf_addr)
    {
        return;
    }
    uint32_t modules[256] = {};
    dynlib_info info_first = {};
    const int rf = kernel_dynlib_info2(m_pid, 0, &info_first);
    const ssize_t module_count = (ssize_t)kernel_dynlib_handle_list(m_pid, modules, _countof(modules));
    if (rf == 0 && module_count > 0)
    {
        for (ssize_t i = 0; i < module_count; i++)
        {
            const uint32_t module_handle = modules[i];
            if (module_handle == m_vo_handle)
            {
                continue;
            }
            dynlib_info info = {};
            int r = kernel_dynlib_info2(m_pid, module_handle, &info);
            if (r == 0)
            {
                apply_videoout_hooks_for_module(info, open_addr, regbuf_addr);
            }
        }
    }
    notify(__FUNCSIG__ ": finalize");
}

bool patch_120hz::patch_120hz_context::upload_symbols()
{
    codebase = m_videoout->obj.eh_frame;
    uint8_t code_copy[sizeof(shellcode)];
    memcpy(code_copy, shellcode, sizeof(shellcode));
    const int64_t lang = console_lang_id();  // v1.6.3: the language of the shellcode's notices
    memcpy(code_copy + shellcode_lang_offset, &lang, sizeof(lang));

    struct sym_entry usual_symlist[] = {
        sym(sceVideoOutOpen, 0),
        sym(sceVideoOutConfigureOutput, 0),
        sym(sceVideoOutIsOutputSupported, 0),
        sym(sceVideoOutRegisterBuffers, 0),
        sym(memset, 0x2),
        sym(vsnprintf, 0x2),
        sym(strlen, 0x2),
        sym(printf, 0x2),
        sym(sceKernelSendNotificationRequest, 0x2001),
        sym(strerror, 0x2),
        sym(strncpy, 0x2),
    };

    for (size_t i = 0; i < _countof(usual_symlist); i++)
    {
        switch (sid(usual_symlist[i].name))
        {
            case sid("sceVideoOutOpen"):
            case sid("sceVideoOutConfigureOutput"):
            case sid("sceVideoOutIsOutputSupported"):
            case sid("sceVideoOutRegisterBuffers"):
            {
                usual_symlist[i].handle = (uint32_t)m_videoout->obj.handle;
                break;
            }
            default:
            {
                break;
            }
        }
    }
    int sym_r = 0;
    sym_r = write_syms(m_pid, code_copy, usual_symlist, _countof(usual_symlist));
    if (sym_r == 0)
    {
        printf("upload %ld usual_symlist okay!\n", _countof(usual_symlist));
    }
    else
    {
        printf("failed to upload %d usual_symlist\n", sym_r);
        return false;
    }
    debugf("codebase: %lx\n", codebase);
    return userland_copyin(m_pid, code_copy, codebase, sizeof(code_copy)) == 0;
}

/**
 * Returns false, with the game's imports untouched, if the shellcode could not be
 * written: pointing them at eh_frame without it would crash the game.
 **/
bool patch_120hz::patch_120hz_context::install_videoout_shellcode()
{
    if (!m_videoout || !m_videoout->obj.mapbase || !m_videoout->obj.mapsize ||
        !m_videoout->obj.eh_frame || m_videoout->obj.eh_frame_size < sizeof(shellcode))
    {
        printf("videoout eh_frame unavailable or too small (%zu < %zu)\n",
               m_videoout ? (size_t)m_videoout->obj.eh_frame_size : 0,
               sizeof(shellcode));
        return false;
    }
    const int pid = m_pid;
    const int kMaxProt = (PROT_EXEC | PROT_READ | PROT_WRITE);
    int mprot_r = 0;
    func_ret(mprot_r = kernel_mprotect(pid, m_videoout->obj.mapbase, m_videoout->obj.mapsize, kMaxProt));
    if (mprot_r != 0)
    {
        return false;
    }
    return upload_symbols();
}

bool patch_120hz::patch_120hz_context::run_120hz_videoout_patch()
{
    if (!install_videoout_shellcode())
    {
        return false;
    }
    apply_videoout_hooks();
    return true;
}
#endif
