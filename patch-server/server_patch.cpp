#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/mman.h>

#include "../shared/platform_kernel.h"

#include "../shared/dynlib.h"
#include "../shared/debug.h"
#include "../shared/server_data.h"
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
        case sid("SceShellCore"):             // only possible if SIGUSR1 is sent with SceShellCore's info
        case sid("SceCdlgApp"):               // common dialog
        case sid("coredump.elf"):             // crash reporter
        case sid("gpudump.elf"):              // crash reporter (possibly PS5 only)
        case sid("orbis-jsc-compiler."):      // ps4
        case sid("orbis-jsc-compiler.self"):  // ps4
        case sid("SecureWebProcess.se"):      // ps4
        case sid("SecureWebProcess.self"):    // ps4
        case sid("SecureUIProcess.sel"):      // ps4
        case sid("SecureUIProcess.self"):     // ps4
        // Our own launcher, which always sets its process name to "120hz-force.elf", even in debug.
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

#if defined(__PROSPERO__)
/**
 * v1.6.4: games with the 120Hz hook, by pid. Each one keeps its title id (to tell it
 * from a later process with the same pid), the address of the hook's "120Hz on" flag
 * (__export_g_120hz_on) and whether it was seen set. Under g_prx_load_patch_mtx.
 **/
struct hfr_game
{
    char title_id[sizeof(app_info::title_id)];
    bool has_title_id;
    uint32_t vo_handle;
    import_hook hooks[kHookedImports];
    uintptr_t on_addr;
    bool on;
    bool link_waited;  // hook_module() already waited for the system to link the game
    // sceVideoOut import slots of each module, by handle
    std::unordered_map<uint32_t, hfr_module> modules;
};
static std::unordered_map<pid_t, hfr_game> g_hfr_games;
// v1.6.4: pids of games that closed with 120Hz on. watch_120hz_games() tells the
// user about them once it has released the lock. Under g_prx_load_patch_mtx.
static std::vector<pid_t> g_hfr_closed;

// v1.6.4: pid's game is gone. Queues the notice if its 120Hz was on.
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
 * Installs the 120Hz VideoOut shellcode into pid once (when libSceVideoOut.sprx is
 * present) and hooks the sceVideoOut imports of every other module, including PRXs
 * loaded after libSceVideoOut.sprx. A failed install is not recorded, so the next
 * module load tries again. Returns how many slots are hooked.
 **/
static size_t do_120hz_patch(const pid_t pid, std::vector<dynlib_info>& infos)
{
    constexpr auto hfr_h = sid("#hfr");
    patch_120hz::patch_120hz_context hfr = {};
    hfr.m_pid = pid;
    auto it = g_hfr_games.find(pid);
    if (it == g_hfr_games.end() || !g_patch_registry.is_patched(pid, 1, hfr_h))
    {
        constexpr auto videoOut_h = sid("libSceVideoOut.sprx");
        const uint32_t videoOut_m = g_patch_registry.find_module(pid, videoOut_h);
        for (dynlib_info& info : infos)
        {
            if (videoOut_m && (uint32_t)info.obj.handle == videoOut_m)
            {
                hfr.m_videoout = &info;
            }
        }
        if (!hfr.m_videoout)
        {
            return 0;
        }
        hfr.m_vo_handle = videoOut_m;
        if (!hfr.install_videoout_shellcode() || !hfr.resolve_hooks())
        {
            return 0;
        }
        g_patch_registry.mark_patched(pid, 1, hfr_h);
        hfr_game game = {};
        app_info inf = {};
        // v1.6.4: without its title id, a later process with this pid can't be told
        // apart, so that game gets no close notice (its modules are still tracked).
        if (sceKernelGetAppInfo(pid, &inf) == 0)
        {
            memcpy(game.title_id, inf.title_id, sizeof(game.title_id));
            game.has_title_id = true;
        }
        game.vo_handle = hfr.m_vo_handle;
        memcpy(game.hooks, hfr.hooks, sizeof(game.hooks));
        game.on_addr = hfr.codebase + patch_120hz::g_120hz_on_offset;
        it = g_hfr_games.insert_or_assign(pid, std::move(game)).first;
    }

    hfr_game& game = it->second;
    size_t hooked = 0;
    for (const dynlib_info& info : infos)
    {
        const uint32_t module_handle = (uint32_t)info.obj.handle;
        if (module_handle != game.vo_handle)
        {
            const module_view mod = {info.path, info.obj.dynsec, info.obj.mapbase, info.obj.mapsize};
            hooked += hook_module(pid, mod, game.hooks, game.modules[module_handle], game.link_waited);
        }
    }
    return hooked;
}
#endif

/**
 * Held for the whole patch, from the first read of the game to its SIGCONT, by the
 * server thread (run_elf_user_patch, new process) and by the main thread (run_patch,
 * module-load signal). Only one patch runs at a time, so a process gets the 120Hz
 * hook once and two threads never write into it together.
 * v1.6.3: it covers the whole patch and not only run_prx_load_patch, so that
 * exit_when_idle() can wait for the patch in progress.
 **/
static std::mutex g_prx_load_patch_mtx;

// The caller holds g_prx_load_patch_mtx. Returns how many sceVideoOut import slots are hooked.
static size_t run_prx_load_patch(const client_data& read_client)
{
    const pid_t pid = read_client.clientPid;
    std::vector<dynlib_info> infos(256);
    const int module_count = kernel_dynlib_info_list(pid, infos.data(), infos.size());
    if (module_count <= 0)
    {
        printf("kernel_dynlib_info_list failed %d\n", module_count);
        return 0;
    }
    infos.resize(module_count);
    for (dynlib_info& info : infos)
    {
        const uint32_t module_handle = (uint32_t)info.obj.handle;
        const char* prx_base = basename(info.path);
        if (!prx_base || !prx_base[0])
        {
            continue;
        }
        const auto prx_base_h = sid(prx_base);
        if (!g_patch_registry.is_patched(pid, module_handle, prx_base_h))
        {
            g_patch_registry.mark_patched(pid, module_handle, prx_base_h);
            printf("pid=%d module=%s handle=0x%x\n", pid, info.path, module_handle);
        }
    }
#if defined(__PROSPERO__)
    // v1.6.1: it runs after marking this round's modules, so that a libSceVideoOut loaded last is found in this round
    return do_120hz_patch(pid, infos);
#else
    return 0;
#endif
}

/**
 * Finds the libkernel object whose eh_frame holds the module-load hook: handle
 * 0x2001, or 0x1 if that one has no eh_frame. Returns false if neither has one.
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
    // The kernel checks for eh_frame tampering, so processes with libkernel_sys don't get the module-load hook.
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

/**
 * Sends SIGSTOP and waits until the game is really stopped. A thread inside the kernel
 * (for example, linking the game) keeps running until it leaves it and could overwrite
 * the patch. After 100 ms it continues anyway. Returns false if the signal could not be sent.
 **/
static bool stop_game(const pid_t pid, const char* context)
{
    if (kill(pid, SIGSTOP) != 0)
    {
        evlog("%s pid %d: SIGSTOP failed (errno %d)", context, pid, errno);
        return false;
    }
    for (int i = 0; proc_is_stopped(pid) != 1; i++)
    {
        if (i == 50)
        {
            evlog("%s pid %d: not stopped after 100 ms, patching anyway", context, pid);
            break;
        }
        usleep(2000);
    }
    return true;
}

// used to log how long a game was kept stopped
static long now_ms(void)
{
    struct timespec ts = {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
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
        read_client.appid = appinfo.app_id;
        printf("%d %s %s %s\n", read_client.clientPid, info.name, appinfo.title_id, info.path);

        const auto name_hash = sid(info.name);

        if (g_patch_registry.clear_if_exists(read_client.clientPid))
        {
            printf("Cleared stale patch state for pid %d\n", read_client.clientPid);
        }
#if defined(__PROSPERO__)
        // v1.6.4: a new process with this pid means that the old game is gone, even if
        // watch_120hz_games() has not seen it close yet.
        hfr_game_closed(read_client.clientPid);
#endif

        if (is_ps4_title_id(appinfo.title_id))
        {
            // v1.5: PS4 titles are left alone, with no hook and no 120Hz video-out patch
            evlog("%s is a PS4 title, not patching", appinfo.title_id);
        }
        else if (is_system_title_id(appinfo.title_id))
        {
            // v1.6.1: system apps are not games and are left alone, so "120Hz activado" is not shown in them
            evlog("%s is a system app, not patching", appinfo.title_id);
        }
        else if (!is_forbidden_app(name_hash))
        {
            // The process is kept stopped across both the module-load hook and the initial
            // PRX scan. If the system had already stopped it, it is left stopped and no
            // SIGCONT is sent.
            const long start = now_ms();
            const bool already_stopped = proc_is_stopped(read_client.clientPid) == 1;
            bool we_stopped = false;
            if (!already_stopped)
            {
                if (!stop_game(read_client.clientPid, "newproc"))
                {
                    return;
                }
                we_stopped = true;
            }
            size_t hooked = 0;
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
                // ps5-force-120hz: only the 120Hz video-out patch is applied here, without XML game patches
                hooked = run_prx_load_patch(read_client);
            }
            const long elapsed = now_ms() - start;
            if (we_stopped)
            {
                resume_or_kill_pid(read_client.clientPid, "newproc");
            }
            evlog("newproc pid %d %s: %zu sceVideoOut import(s) hooked, stopped for %ld ms", read_client.clientPid, appinfo.title_id, hooked, elapsed);
        }
    }
}

// The hook's handshake block, __export_handshake in host/shellcode_gen.cpp.
struct hook_handshake
{
    uint32_t magic;
    uint32_t req;  // bumped by the hook after each module load
    uint32_t ack;  // written by patch-server: every load up to this req is patched
};
#define HOOK_HANDSHAKE_MAGIC 0x48534b31  // "1KSH"

/**
 * The module-load hook increases req and then sends SIGUSR2 every 100 ms until ack
 * catches up, for at most ~2 s of its own running time. It never stops itself, so a
 * lost signal or a dead patch-server only costs it that wait.
 * This function stops the game, patches it, writes ack and resumes it.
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
        // nothing is ever written into a process that doesn't run the hook
        evlog("handshake pid %d: no hook (magic 0x%x)", pid, hs.magic);
        return;
    }
    if (hs.ack == hs.req)
    {
        // repeated signal of a request already answered
        return;
    }
    const int state = sys_state_current();
    if (!sys_state_allows_patch(state))
    {
        // Without ack the hook retries, and in rest mode it is frozen anyway.
        printf("handshake pid %d: system state %s (%d), not patching\n", pid, sys_state_name(state), state);
        return;
    }
    if (proc_is_stopped(pid) == 1)
    {
        // The hook never stops itself, so it was stopped by the system (rest mode) and is left alone.
        evlog("handshake pid %d: stopped by someone else, not touching it", pid);
        return;
    }
    const long start = now_ms();
    if (!stop_game(pid, "handshake"))
    {
        return;
    }
    size_t hooked = 0;
    client_data read_client = {};
    read_client.clientPid = pid;
    app_info appinfo = {};
    const bool got_info = sceKernelGetAppInfo(pid, &appinfo) == 0;
    if (got_info)
    {
        read_client.appid = appinfo.app_id;
        hooked = run_prx_load_patch(read_client);
    }
    else
    {
        // it is still acknowledged and resumed, because a retry would fail the same way
        evlog("handshake pid %d: sceKernelGetAppInfo failed, resuming without patching", pid);
    }
    // ack is written while the game is still stopped: every module loaded up to req is patched now
    const int ack_r = userland_copyin(pid, &hs.req, hs_addr + offsetof(hook_handshake, ack), sizeof(hs.req));
    const long elapsed = now_ms() - start;
    resume_or_kill_pid(pid, "handshake");
    // logged after SIGCONT, so that the file write doesn't keep the game stopped
    evlog("handshake pid %d %s: req %u answered (ack write %d), %zu sceVideoOut import(s) hooked, stopped for %ld ms", pid, got_info ? appinfo.title_id : "?", hs.req, ack_r, hooked, elapsed);
}

/**
 * v1.6.4: run by the main thread each time it wakes (every 5 s, or sooner on a
 * signal). It records when a hooked game turns 120Hz on and tells the user when that
 * game closes. Nothing is undone, because the system leaves 120Hz at that point.
 * The flag is read while the game runs, since it can't be read once the game is gone.
 * The notices are sent after the lock is released, so that a new process doesn't
 * have to wait for them.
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
            // another title with the same pid also means that our game is gone
            if (proc_gone(pid) || (got_info && strncmp(inf.title_id, game.title_id, sizeof(game.title_id)) != 0))
            {
                ++it;  // hfr_game_closed erases pid's entry
                hfr_game_closed(pid);
                continue;
            }
            uint8_t on = 0;
            // it is only read while the pid is known to be our game and the game is not stopped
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
 * resumes its game), and exits the process while still holding the lock, so that
 * no thread is left halfway through a read or write into another process.
 * _exit is used instead of exit because the server thread is still running and
 * static destructors must not run.
 **/
[[noreturn]] void exit_when_idle(void)
{
    g_prx_load_patch_mtx.lock();
    evlog("server: no patch in progress, exiting");
    _exit(0);
}
