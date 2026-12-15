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
#include "../shared/app_info.h"
#include "../shared/ps4_title.h"
#include "../shared/macro.h"
#include "../shared/memory.h"
#include "../shared/stringid.hpp"

#include "../shared/notify.h"
#include "../shared/proc_rw.h"
#include "../shared/patch_frame_context.h"
#include "../shared/shellcode_symbol.h"
#include "patch_reg.hpp"

#include <libgen.h>

#include <arpa/inet.h>
#include <netinet/in.h>

#include <pthread.h>
#include <pthread_np.h>

#include <mutex>
#include <unordered_map>
#include <vector>

#include "../shared/my_assert.h"
#include "../shared/evlog.h"
#include "../shared/lang.h"
#include "../shared/proc.h"
#include "../shared/sys_state.h"

#include "server_120hz_patch.hpp"

void patch_prx_load_for_signal(patch_frame_context& ctx, const client_data& read_client);
uintptr_t hook_handshake_addr(const uintptr_t codebase);

static bool is_forbidden_app(const uint32_t name)
{
    switch (name)
    {
        case sid("SceShellUI"):
        case sid("SceNKUIProcess"):           // ps4
        case sid("SceNKNetworkProcess"):      // ps4
        case sid("SceNKWebProcess"):          // ps5
        case sid("SceShellCore"):             // impossible unless you send sigusr1 with shellcore info
        case sid("SceCdlgApp"):               // common dialog
        case sid("coredump.elf"):             // crash reporter
        case sid("gpudump.elf"):              // crash reporter, ps5 only?
        case sid("orbis-jsc-compiler."):      // ps4
        case sid("orbis-jsc-compiler.self"):  // ps4
        case sid("SecureWebProcess.se"):      // ps4
        case sid("SecureWebProcess.self"):    // ps4
        case sid("SecureUIProcess.sel"):      // ps4
        case sid("SecureUIProcess.self"):     // ps4
        // ours, oops! (the launcher always sets its process name to "120hz-force.elf", even in debug)
        case sid("patch.elf"):
        case sid("patch-server.elf"):
        case sid("120hz-force.elf"):
        case sid("120hz-force-debug.elf"):
        case sid("ps5120hz.elf"):
        {
            printf("forbidden title '#%08x\n", name);
            return true;
        }
        default:
        {
            break;
        }
    }
    return false;
}

static PatchRegistry g_patch_registry;

struct dynlib_list
{
    dynlib_info first;
#if defined(__PROSPERO__)
    dynlib_info videoout;
#endif
};
#if defined(__PROSPERO__)
/**
 * v1.6.4: games with the 120Hz hook, by pid: its title id (to tell it from a
 * later process with the same pid), where the hook's "120Hz on" flag is
 * (__export_g_120hz_on) and whether it was seen set. Under g_prx_load_patch_mtx.
 **/
struct hfr_game
{
    char title_id[sizeof(app_info::title_id)];
    bool has_title_id;
    uint32_t vo_handle;
    uintptr_t codebase;
    uintptr_t on_addr;
    bool on;
    // modules already scanned for sceVideoOut imports (handle -> mapbase)
    std::unordered_map<uint32_t, uintptr_t> hooked_modules;
};
static std::unordered_map<pid_t, hfr_game> g_hfr_games;
// v1.6.4: pids of games that closed with 120Hz on, for watch_120hz_games() to
// tell the user once it has let go of the lock. Under g_prx_load_patch_mtx.
static std::vector<pid_t> g_hfr_closed;

// v1.6.4: pid's game is gone; queue the notice if its 120Hz was on
static void hfr_game_closed(const pid_t pid)
{
    const auto it = g_hfr_games.find(pid);
    if (it == g_hfr_games.end())
    {
        return;
    }
    if (it->second.has_title_id && it->second.on)
    {
        g_hfr_closed.push_back(pid);
    }
    g_hfr_games.erase(it);
}

/**
 * Installs the 120Hz VideoOut shellcode into pid once (when libSceVideoOut.sprx
 * is present) and relocates sceVideoOut imports in any module not yet scanned
 * (including PRXs loaded after libSceVideoOut.sprx). A failed shellcode upload
 * is not recorded, so the next module load tries again.
 **/
static void do_120hz_patch(const pid_t pid, dynlib_list& info_list, patch_120hz::patch_120hz_context& hfr, const uint32_t* modules, const ssize_t module_count)
{
    constexpr auto hfr_h = sid("#hfr");
    auto it = g_hfr_games.find(pid);
    if (it == g_hfr_games.end() || !g_patch_registry.is_patched(pid, 1, hfr_h))
    {
        constexpr auto videoOut_h = sid("libSceVideoOut.sprx");
        const uint32_t videoOut_m = g_patch_registry.find_module(pid, videoOut_h);
        if (!videoOut_m || kernel_dynlib_info2(pid, videoOut_m, &info_list.videoout) != 0)
        {
            return;
        }
        hfr.m_videoout = &info_list.videoout;
        hfr.m_vo_handle = (uint32_t)hfr.m_videoout->obj.handle;
        if (!hfr.install_videoout_shellcode())
        {
            return;
        }
        g_patch_registry.mark_patched(pid, 1, hfr_h);
        hfr_game game = {};
        app_info inf = {};
        // v1.6.4: without its title id a later process with this pid can't be
        // told apart, so that game gets no close notice (we still track hooked_modules)
        if (sceKernelGetAppInfo(pid, &inf) == 0)
        {
            memcpy(game.title_id, inf.title_id, sizeof(game.title_id));
            game.has_title_id = true;
        }
        game.vo_handle = hfr.m_vo_handle;
        game.codebase = hfr.codebase;
        game.on_addr = hfr.codebase + patch_120hz::g_120hz_on_offset;
        it = g_hfr_games.insert_or_assign(pid, std::move(game)).first;
    }

    hfr_game& game = it->second;
    hfr.m_vo_handle = game.vo_handle;
    hfr.codebase = game.codebase;

    bool resolved = false;
    uintptr_t open_addr = 0;
    uintptr_t regbuf_addr = 0;
    bool notified_start = false;
    for (ssize_t i = 0; i < module_count; i++)
    {
        const uint32_t module_handle = modules[i];
        if (module_handle == game.vo_handle)
        {
            continue;
        }
        dynlib_info info = {};
        if (kernel_dynlib_info2(pid, module_handle, &info) != 0)
        {
            continue;
        }
        const auto prev = game.hooked_modules.find(module_handle);
        if (prev != game.hooked_modules.end() && prev->second == info.obj.mapbase)
        {
            continue;
        }
        if (!resolved)
        {
            open_addr = kernel_dynlib_dlsym(pid, game.vo_handle, "sceVideoOutOpen");
            regbuf_addr = kernel_dynlib_dlsym(pid, game.vo_handle, "sceVideoOutRegisterBuffers");
            resolved = true;
            if (!open_addr)
            {
                printf("can't find symbol sceVideoOutOpen with handle 0x%08x\n", game.vo_handle);
            }
            if (!regbuf_addr)
            {
                printf("can't find symbol sceVideoOutRegisterBuffers with handle 0x%08x\n", game.vo_handle);
            }
            if (!open_addr && !regbuf_addr)
            {
                break;
            }
            notify(__FUNCSIG__ ": searching for functions, this will take sometime...");
            notified_start = true;
        }
        hfr.apply_videoout_hooks_for_module(info, open_addr, regbuf_addr);
        game.hooked_modules[module_handle] = info.obj.mapbase;
    }
    if (notified_start)
    {
        notify(__FUNCSIG__ ": finalize");
    }
}
#endif

/**
 * Held by the server thread (run_elf_user_patch, new process) and the main
 * thread (run_patch, module-load signal) for the whole patch, from the first
 * read of the game to its SIGCONT: one at a time, so a process gets the 120Hz
 * hook once and two threads never write into it together.
 * v1.6.3: also the whole patch and not only run_prx_load_patch, so that
 * exit_when_idle() can wait for the patch in progress.
 **/
static std::mutex g_prx_load_patch_mtx;

// the caller holds g_prx_load_patch_mtx
static void run_prx_load_patch(const client_data& read_client)
{
    uint32_t modules[256] = {};
    dynlib_list info_list = {};
    const int rf = kernel_dynlib_info2(read_client.clientPid, 0, &info_list.first);
    const ssize_t module_count = (ssize_t)kernel_dynlib_handle_list(read_client.clientPid, modules, _countof(modules));
    if (rf == 0 && module_count > 0)
    {
#if defined(__PROSPERO__)
        patch_120hz::patch_120hz_context hfr = {};
        hfr.m_pid = read_client.clientPid;
#endif
        for (ssize_t i = 0; i < module_count; i++)
        {
            const uint32_t module_handle = modules[i];
            dynlib_info info = {};
            const int r = kernel_dynlib_info2(read_client.clientPid, module_handle, &info);
            if (r == 0)
            {
                const char* prx_base = basename(info.path);
                if (prx_base && prx_base[0])
                {
                    const auto prx_base_h = sid(prx_base);
                    if (!g_patch_registry.is_patched(read_client.clientPid, module_handle, prx_base_h))
                    {
                        g_patch_registry.mark_patched(read_client.clientPid, module_handle, prx_base_h);
                        // if (0)
                        {
                            printf("proc=%s pid=%d module=%s handle=0x%x\n",
                                   info_list.first.path,
                                   read_client.clientPid,
                                   info.path,
                                   module_handle);
                        }
                    }
                }
                else
                {
                    if (0)
                    {
                        printf("Already patched, skipping: proc=%s pid=%d module=%s handle=0x%x\n",
                               info_list.first.path,
                               read_client.clientPid,
                               info.path,
                               module_handle);
                    }
                }
            }
            else
            {
                printf("kernel_dynlib_info2 failed %d\n", r);
            }
        }
#if defined(__PROSPERO__)
        // v1.6.1: after marking this round's modules, so a libSceVideoOut loaded last is found now
        do_120hz_patch(read_client.clientPid, info_list, hfr, modules, module_count);
#endif
    }
}

/**
 * The libkernel object whose eh_frame holds the module-load hook:
 * handle 0x2001, or 0x1 if that one has no eh_frame. Returns false if neither has one.
 **/
static bool hook_frame_obj(const pid_t pid, dynlib_obj_t* obj)
{
    for (const unsigned int handle : {0x2001u, 0x1u})
    {
        memset(obj, 0, sizeof(*obj));
        kernel_dynlib_obj(pid, handle, obj);
        if (obj->eh_frame && obj->eh_frame_size)
        {
            return true;
        }
    }
    return false;
}

static bool has_libkernel_sys(const pid_t pid)
{
    // kernel check for eh_frame tampering, not okay!
    uint32_t h = 0;
    kernel_dynlib_handle(pid, "libkernel_sys.sprx", &h);
    return h == 0;
}

static void resume_or_kill_pid(const pid_t pid, const char* context)
{
    int r = 0;
    perror_on_non_zero(r = kill(pid, SIGCONT), r);
    if (r && proc_gone(pid))
    {
        evlog("%s pid %d: exited before SIGCONT", context, pid);
        return;
    }
    if (r)
    {
        notify(
            "failed to send sigcont to pid %d\n"
            "trying one more time.",
            pid);
        perror_on_non_zero(r = kill(pid, SIGCONT), r);
        if (r && !proc_gone(pid))
        {
            notify("somehow failed to sigcont pid %d again, killing it now!\n", pid);
            notify_release(L10N("El juego no se pudo reanudar y se ha cerrado.", "The game could not be resumed and was closed."));
            perror_on_non_zero(r = kill(pid, SIGKILL), r);
        }
    }
}

void run_elf_user_patch(client_data& read_client)
{
    std::lock_guard<std::mutex> lock(g_prx_load_patch_mtx);
    const bool enable_prx_patch = has_libkernel_sys(read_client.clientPid);
    app_info appinfo = {};
    dynlib_info info = {};
    const int r = kernel_dynlib_info2(read_client.clientPid, 0, &info);
    if (r == 0 && sceKernelGetAppInfo(read_client.clientPid, &appinfo) == 0)
    {
        // dump_dynlib_obj(&info.obj);
        read_client.appid = appinfo.app_id;
        printf("%d %s %s %s\n", read_client.clientPid, info.name, appinfo.title_id, info.path);

        const auto name_hash = sid(info.name);

        if (g_patch_registry.clear_if_exists(read_client.clientPid))
        {
            printf("Cleared stale patch state for pid %d\n", read_client.clientPid);
        }
#if defined(__PROSPERO__)
        // v1.6.4: a new process with this pid means the old game is gone, even if
        // watch_120hz_games() did not see it close yet
        hfr_game_closed(read_client.clientPid);
#endif

        if (is_ps4_title_id(appinfo.title_id))
        {
            // v1.5: PS4 titles are left alone, no hook and no 120Hz video-out patch
            evlog("%s is a PS4 title, not patching", appinfo.title_id);
        }
        else if (is_system_title_id(appinfo.title_id))
        {
            // v1.6.1: system apps are not games; leave them alone, so no "120Hz activado" in them
            evlog("%s is a system app, not patching", appinfo.title_id);
        }
        else if (!is_forbidden_app(name_hash))
        {
            // Keep the process stopped across both the module-load hook and the
            // initial PRX scan; if it was already stopped by the system, leave it
            // stopped instead of sending SIGCONT.
            const bool already_stopped = proc_is_stopped(read_client.clientPid) == 1;
            bool we_stopped = false;
            if (!already_stopped)
            {
                if (kill(read_client.clientPid, SIGSTOP) != 0)
                {
                    evlog("newproc pid %d: SIGSTOP failed (errno %d)", read_client.clientPid, errno);
                    return;
                }
                we_stopped = true;
            }
            if (enable_prx_patch)
            {
                patch_frame_context libkernel_eh_frame_patch = {};
                if (hook_frame_obj(read_client.clientPid, &libkernel_eh_frame_patch.frame_info.obj))
                {
                    libkernel_eh_frame_patch.frame_start = libkernel_eh_frame_patch.frame_info.obj.eh_frame;
                    libkernel_eh_frame_patch.frame_size = libkernel_eh_frame_patch.frame_info.obj.eh_frame_size;
                    patch_prx_load_for_signal(libkernel_eh_frame_patch, read_client);
                }
            }
            const char* mod_base = basename(info.path);
            if (mod_base && *mod_base)
            {
                // ps5-force-120hz: no XML game patches here, only the 120Hz video-out patch.
                run_prx_load_patch(read_client);
            }
            if (we_stopped)
            {
                resume_or_kill_pid(read_client.clientPid, "newproc");
            }
        }
    }
}

// the hook's handshake block, __export_handshake in host/shellcode_gen.cpp
struct hook_handshake
{
    uint32_t magic;
    uint32_t req;  // bumped by the hook after each module load
    uint32_t ack;  // written by us: every load up to this req is patched
};
#define HOOK_HANDSHAKE_MAGIC 0x48534b31  // "1KSH"

/**
 * The module-load hook bumps req, then sends SIGUSR2 every 100 ms until ack catches up,
 * for at most ~2 s of its own running time. It never stops itself, so a lost signal
 * or a dead patch-server costs it only that wait.
 * We stop the game, patch it, write ack and resume it.
 **/
void run_patch(int signo, pid_t pid)
{
    if (signo != SIGUSR2)
    {
        return;
    }
    std::lock_guard<std::mutex> lock(g_prx_load_patch_mtx);
    dynlib_obj_t obj = {};
    hook_handshake hs = {};
    if (!hook_frame_obj(pid, &obj))
    {
        evlog("handshake pid %d: no libkernel eh_frame", pid);
        return;
    }
    const uintptr_t hs_addr = hook_handshake_addr(obj.eh_frame);
    if (userland_copyout(pid, hs_addr, &hs, sizeof(hs)) != 0 || hs.magic != HOOK_HANDSHAKE_MAGIC)
    {
        // never write into a process that doesn't run the hook
        evlog("handshake pid %d: no hook (magic 0x%x)", pid, hs.magic);
        return;
    }
    if (hs.ack == hs.req)
    {
        // a re-send of a request already answered
        return;
    }
    const int state = sys_state_current();
    if (!sys_state_allows_patch(state))
    {
        // no ack: the hook retries, and in rest mode it is frozen anyway
        printf("handshake pid %d: system state %s (%d), not patching\n", pid, sys_state_name(state), state);
        return;
    }
    if (proc_is_stopped(pid) == 1)
    {
        // the hook never stops itself, so this stop is the system's (rest mode): leave it alone
        evlog("handshake pid %d: stopped by someone else, not touching it", pid);
        return;
    }
    if (kill(pid, SIGSTOP) != 0)
    {
        evlog("handshake pid %d: SIGSTOP failed (errno %d)", pid, errno);
        return;
    }
    client_data read_client = {};
    read_client.clientPid = pid;
    app_info appinfo = {};
    const bool got_info = sceKernelGetAppInfo(pid, &appinfo) == 0;
    if (got_info)
    {
        read_client.appid = appinfo.app_id;
        run_prx_load_patch(read_client);
    }
    else
    {
        // still ack and resume it, a retry would fail the same way
        evlog("handshake pid %d: sceKernelGetAppInfo failed, resuming without patching", pid);
    }
    // ack while it is still stopped: every module loaded up to req is patched now
    const int ack_r = userland_copyin(pid, &hs.req, hs_addr + offsetof(hook_handshake, ack), sizeof(hs.req));
    resume_or_kill_pid(pid, "handshake");
    // log after SIGCONT, so the file write doesn't keep the game stopped
    evlog("handshake pid %d %s: req %u answered (ack write %d)", pid, got_info ? appinfo.title_id : "?", hs.req, ack_r);
}

/**
 * v1.6.4: run by the main thread each time it wakes (every 5 s, or sooner on a
 * signal). Notes when a hooked game turns 120Hz on, and tells the user when such
 * a game closes: the system leaves 120Hz then; we undo nothing.
 * The flag is read while the game runs: it can't be read once the game is gone.
 * The notices go out after the lock is let go, so a new process is not kept
 * waiting on them.
 **/
void watch_120hz_games(void)
{
#if defined(__PROSPERO__)
    std::vector<pid_t> closed;
    {
        std::lock_guard<std::mutex> lock(g_prx_load_patch_mtx);
        for (auto it = g_hfr_games.begin(); it != g_hfr_games.end();)
        {
            const pid_t pid = it->first;
            hfr_game& game = it->second;
            app_info inf = {};
            const bool got_info = game.has_title_id && sceKernelGetAppInfo(pid, &inf) == 0;
            // another title with the same pid means our game is gone too
            if (proc_gone(pid) || (got_info && strncmp(inf.title_id, game.title_id, sizeof(game.title_id)) != 0))
            {
                ++it;  // hfr_game_closed erases pid's entry
                hfr_game_closed(pid);
                continue;
            }
            uint8_t on = 0;
            // only read it while the pid is known to be our game, and not while it is stopped
            if (game.has_title_id && !game.on && got_info && proc_is_stopped(pid) == 0 && userland_copyout(pid, game.on_addr, &on, sizeof(on)) == 0 && on)
            {
                game.on = true;
            }
            ++it;
        }
        closed.swap(g_hfr_closed);
    }
    for (const pid_t pid : closed)
    {
        notify("pid %d closed, its 120Hz is off\n", pid);
        notify_release(L10N("120Hz desactivado al cerrar el juego.", "120Hz off: the game was closed."));
        evlog("pid %d closed with 120Hz on", pid);
    }
#endif
}

/**
 * v1.6.3: clean stop (SIGTERM). Waits for the patch in progress, if any (it
 * resumes its game), then exits the process still holding the lock, so no
 * thread is left halfway through a read or write into another process.
 * _exit, not exit: the server thread is still running, so no static
 * destructors.
 **/
[[noreturn]] void exit_when_idle(void)
{
    g_prx_load_patch_mtx.lock();
    evlog("server: no patch in progress, exiting");
    _exit(0);
}
