#include "server_120hz_patch.hpp"
#include "../shared/memory.h"
#include "../shared/proc_rw.h"
#include "../shared/notify.h"
#include "../shared/lang.h"
#include <ps5/nid.h>

#if defined(__PROSPERO__)
namespace patch_120hz
{
#include "videoout_120hz.h"
const uintptr_t g_120hz_on_offset = __export_g_120hz_on_offset;
}  // namespace patch_120hz

static const char* const k_import_names[patch_120hz::kHookedImports] = {"sceVideoOutOpen", "sceVideoOutRegisterBuffers"};
static const uintptr_t k_import_hooks[patch_120hz::kHookedImports] = {
    patch_120hz::sym_hook(sceVideoOutOpen),
    patch_120hz::sym_hook(sceVideoOutRegisterBuffers),
};

bool patch_120hz::patch_120hz_context::resolve_targets()
{
    for (size_t i = 0; i < kHookedImports; i++)
    {
        targets[i] = kernel_dynlib_dlsym(m_pid, m_vo_handle, k_import_names[i]);
        if (!targets[i])
        {
            printf("can't find symbol %s with handle 0x%08x\n", k_import_names[i], m_vo_handle);
            return false;
        }
    }
    return true;
}

/**
 * Points every slot that is ready at its hook. Returns how many slots hold their hook.
 **/
size_t patch_120hz::patch_120hz_context::write_slots(const hfr_module& state) const
{
    size_t hooked = 0;
    for (const import_slot& slot : state.slots)
    {
        const uintptr_t target = targets[slot.which];
        const uintptr_t hook = codebase + k_import_hooks[slot.which];
        uintptr_t value = 0;
        if (userland_copyout(m_pid, slot.addr, &value, sizeof(value)) != 0)
        {
            continue;
        }
        if (value == hook)
        {
            hooked++;
        }
        else if (import_slot_ready(m_pid, slot.addr, value, target))
        {
            const int r = userland_copyin(m_pid, &hook, slot.addr, sizeof(hook));
            printf("%s slot 0x%lx: 0x%lx -> 0x%lx (%d)\n", k_import_names[slot.which], slot.addr, value, hook, r);
            hooked += r == 0;
        }
    }
    return hooked;
}

/**
 * Fallback, the only way before v2.0.0: search the module's whole memory for the
 * functions' addresses. Takes from seconds to minutes in a big game.
 **/
void patch_120hz::patch_120hz_context::scan_slots(const dynlib_info& mod, hfr_module& state) const
{
    notify("no usable import table in %s, searching its memory, this will take some time...", mod.path);
    state.scanned = true;
    for (size_t i = 0; i < kHookedImports; i++)
    {
        const uintptr_t addr = pid_chunk_scan_data(m_pid, mod.obj.mapbase, mod.obj.mapsize, &targets[i], sizeof(targets[i]), 0);
        if (addr)
        {
            state.slots.push_back({addr, i});
        }
    }
}

/**
 * Hooks the module's sceVideoOut imports. Called again on every module load: it
 * costs a read per slot, and it retries a failed write and puts back a hook that
 * the system overwrote when it linked a slot later. Returns how many slots are hooked.
 **/
size_t patch_120hz::patch_120hz_context::hook_module(const dynlib_info& mod, hfr_module& state) const
{
    const bool first_time = state.mapbase != mod.obj.mapbase;
    if (first_time)
    {
        state = {};
        state.mapbase = mod.obj.mapbase;
        char nid_buf[kHookedImports][12] = {};
        const char* nids[kHookedImports] = {};
        for (size_t i = 0; i < kHookedImports; i++)
        {
            nids[i] = nid_encode(k_import_names[i], nid_buf[i]);
        }
        import_slot found[16] = {};
        const int n = import_slots_find(mod.obj.dynsec, mod.obj.mapbase, mod.obj.mapsize, nids, kHookedImports, found, _countof(found));
        if (n < 0)
        {
            scan_slots(mod, state);
        }
        else
        {
            state.slots.assign(found, found + n);
        }
    }
    size_t hooked = write_slots(state);
    // the slots may just not be linked yet; if they still aren't on the next load, search the old way, once
    if (!hooked && !first_time && !state.slots.empty() && !state.scanned)
    {
        scan_slots(mod, state);
        hooked = write_slots(state);
    }
    return hooked;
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
#endif
