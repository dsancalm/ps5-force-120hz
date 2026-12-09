// ps5-force-120hz — single-payload bundle.
//
// This ELF embeds the two sub-payloads of the 120Hz feature and spawns them
// through the Prospero elfldr:
//   * patch-server.elf — resident; receives new-game notifications from the
//     SceShellCore hook and injects the sceVideoOut 120Hz patch into each game.
//   * patch.elf        — one-shot; patches SceShellCore to (a) unlock the
//     kHFR/kVRR app attributes and (b) notify patch-server on each game launch.
// It then stays resident as a watcher (v1.6, watch_ps_patch_system below).
//
// Derived from illusionyy/ps-patch-system (Apache-2.0); see NOTICE.

#include <stdio.h>
#include <stdint.h>  // need this order nya
#include <unistd.h>  // need this order nya
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

extern "C"
{
#include "../shared/debug.h"
#include "../shared/macro.h"
#include <elfldr.h>
}

#include "../shared/evlog.h"
#include "../shared/lang.h"
#include "../shared/notify.h"
#include "../shared/proc.h"
#include "../shared/path.h"
#include "../shared/server_data.h"
#include "pps_watch.hpp"
#include "utils.hpp"

#include <generated/patch_elf.inc.h>
#include <generated/patch_server_elf.inc.h>

static const int O_WRONLY_ = 2;
extern "C" int open(const char* path, int mode);
extern "C" const char* basename(const char* path);

static void __attribute__((constructor)) set_thread_name(void)
{
    syscall(SYS_thr_set_name, -1, ELF_NAME);
    puts("set thread name to " ELF_NAME);
}

/**
 * CHECK_YES if something already listens on 0.0.0.0:port (bind fails with
 * EADDRINUSE), CHECK_NO if the port is free, CHECK_UNKNOWN on any other error.
 * SO_REUSEADDR only skips TIME_WAIT leftovers; it does not allow binding next to a listener.
 **/
static check_result port_in_use(const int port)
{
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        evlog("port %d: socket failed, errno %d", port, errno);
        return CHECK_UNKNOWN;
    }
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    const int rc = bind(fd, (struct sockaddr*)&addr, sizeof(addr));
    const int err = errno;  // before close() can change it
    close(fd);
    if (rc == 0)
    {
        return CHECK_NO;
    }
    if (err != EADDRINUSE)
    {
        evlog("port %d: bind failed, errno %d", port, err);
        return CHECK_UNKNOWN;
    }
    return CHECK_YES;
}

/**
 * CHECK_YES if one of pid's threads is named with our server's mark, the
 * current or the old one (pps_is_own_server_mark). The listing is the
 * KERN_PROC_PID | KERN_PROC_INC_THREAD sysctl: one kinfo_proc per thread.
 * CHECK_UNKNOWN if the listing could not be read or does not look right.
 **/
static_assert(sizeof(OWN_SERVER_MARK) <= TDNAMLEN + 1, "OWN_SERVER_MARK must fit in ki_tdname");
static_assert(sizeof(OLD_OWN_SERVER_MARK) <= TDNAMLEN + 1, "OLD_OWN_SERVER_MARK must fit in ki_tdname");

static check_result has_own_mark_thread(const pid_t pid)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID | KERN_PROC_INC_THREAD, pid};
    size_t buf_size = 0;
    if (sysctl(mib, 4, 0, &buf_size, 0, 0) || buf_size == 0)
    {
        return CHECK_UNKNOWN;
    }
    buf_size *= 2;  // threads may appear between the two calls
    uint8_t* buf = (uint8_t*)malloc(buf_size);
    if (!buf)
    {
        return CHECK_UNKNOWN;
    }
    check_result result = CHECK_UNKNOWN;
    if (sysctl(mib, 4, buf, &buf_size, 0, 0) == 0)
    {
        result = CHECK_NO;
        const uint8_t* const end = buf + buf_size;
        for (const uint8_t* ptr = buf; ptr < end;)
        {
            // a whole kinfo_proc must fit, and ki_structsize must move us forward
            if ((size_t)(end - ptr) < sizeof(struct kinfo_proc))
            {
                result = CHECK_UNKNOWN;
                break;
            }
            const struct kinfo_proc* ki = (const struct kinfo_proc*)ptr;
            if (ki->ki_structsize <= 0)
            {
                result = CHECK_UNKNOWN;
                break;
            }
            if (pps_is_own_server_mark(ki->ki_tdname, sizeof(ki->ki_tdname)))
            {
                result = CHECK_YES;
                break;
            }
            ptr += ki->ki_structsize;
        }
    }
    free(buf);
    return result;
}

// ps-patch-system's settings file, see pps_watch.hpp
#define PPS_SETTINGS_PATH USER_PATCH_PATH "/" XML_SETTINGS_FILE

#define NOT_APPLIED_ES " No se aplica nada y se cierra."
#define NOT_APPLIED_EN " Nothing is applied and it closes."

/**
 * Returns the notice to show if ps-patch-system may be running, or 0 if
 * nothing points to it. Our own server is also "patch-server.elf"
 * (SceShellCore's hook finds it by that name), so it is told apart by its
 * OWN_SERVER_MARK (or OLD_OWN_SERVER_MARK) listener thread. When a check
 * fails we cannot tell, and stop too: two copies hooking the same functions
 * is the worse outcome.
 **/
static const char* detect_ps_patch_system(void)
{
    // ps-patch-system's web UI; 120hz-force never runs it
    if (findpid("patch-web.elf") > 0)
    {
        return pps_notice(pps_read_120hz(PPS_SETTINGS_PATH), console_lang_id());
    }
    // a server without our mark: ps-patch-system, a payload that bundles it,
    // or ps5120hz v1.2 or older, the old name (those had no mark)
    const pid_t server = findpid("patch-server.elf");
    if (server > 0)
    {
        switch (has_own_mark_thread(server))
        {
            case CHECK_YES:
                break;
            case CHECK_NO:
                return L10N("ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf)." NOT_APPLIED_ES,
                            "ps-patch-system (or ps5120hz <= v1.2) is already running (process patch-server.elf)." NOT_APPLIED_EN);
            case CHECK_UNKNOWN:
                return L10N("No se pudo comprobar de quién es el proceso patch-server.elf (¿ps-patch-system?)." NOT_APPLIED_ES,
                            "Could not check whose process patch-server.elf is (ps-patch-system?)." NOT_APPLIED_EN);
        }
    }
    // its ports, in case it runs under other process names. Any program could
    // use them, so the notice only says the port is taken.
    switch (port_in_use(WEB_PORT))
    {
        case CHECK_NO:
            break;
        case CHECK_YES:
            return L10N("El puerto " xstr(WEB_PORT) " (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa." NOT_APPLIED_ES,
                        "Port " xstr(WEB_PORT) " (ps-patch-system's web) is already in use: it may be ps-patch-system or another program." NOT_APPLIED_EN);
        case CHECK_UNKNOWN:
            return L10N("No se pudo comprobar el puerto " xstr(WEB_PORT) " (¿ps-patch-system activo?)." NOT_APPLIED_ES,
                        "Could not check port " xstr(WEB_PORT) " (ps-patch-system running?)." NOT_APPLIED_EN);
    }
    if (server <= 0)
    {
        switch (port_in_use(SERVER_PORT))
        {
            case CHECK_NO:
                break;
            case CHECK_YES:
                return L10N("El puerto 23916 (el del servidor de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa." NOT_APPLIED_ES,
                            "Port 23916 (ps-patch-system's server) is already in use: it may be ps-patch-system or another program." NOT_APPLIED_EN);
            case CHECK_UNKNOWN:
                return L10N("No se pudo comprobar el puerto 23916 (¿ps-patch-system activo?)." NOT_APPLIED_ES,
                            "Could not check port 23916 (ps-patch-system running?)." NOT_APPLIED_EN);
        }
    }
    return 0;
}

// pid of the running watcher; a newer 120hz-force load takes over by writing its own
#define WATCH_PID_FILE BACKUP_DATA_PATCH_PATH "/120hz-force-watch.pid"
#define WATCH_PERIOD_S 2
// ps-patch-system's server kills ours as it starts, give it this long first
#define OWN_SERVER_GRACE_S 3

// v1.6.3: the watcher of v1.6 to v1.6.2, then called ps5120hz
#define OLD_WATCH_NAME "ps5120hz.elf"
#define OLD_WATCH_PID_FILE BACKUP_DATA_PATCH_PATH "/ps5120hz-watch.pid"

/**
 * After an update the old watcher would keep running next to ours: it
 * doesn't know our pid file. It only sleeps between checks and leaves
 * SIGTERM to its default action, so SIGTERM ends it safely.
 **/
static void stop_old_watcher(void)
{
    const pid_t old = findpid(OLD_WATCH_NAME);
    if (old > 0)
    {
        const int r = kill(old, SIGTERM);
        evlog("old watcher " OLD_WATCH_NAME " pid %d: SIGTERM %s (errno %d)", old, r == 0 ? "sent" : "failed", r == 0 ? 0 : errno);
    }
    // it also exits on its next check when its pid file names another watcher,
    // in case it runs under another process name (payload.elf)
    if (FILE* f = fopen(OLD_WATCH_PID_FILE, "w"))
    {
        fprintf(f, "%d\n", getpid());
        fclose(f);
    }
}

/**
 * The pid in the watcher's pid file, or 0 if it can't be read.
 **/
static pid_t read_watch_pid(void)
{
    FILE* f = fopen(WATCH_PID_FILE, "r");
    if (!f)
    {
        return 0;
    }
    int pid = 0;
    if (fscanf(f, "%d", &pid) != 1 || pid < 0)
    {
        pid = 0;
    }
    fclose(f);
    return pid;
}

/**
 * The sub-payloads are our children (elfldr_spawn forks them), and now that
 * this process stays alive a child that exits may stay a zombie until it is
 * reaped: patch.elf right away, patch-server.elf once killed. A zombie still
 * shows up in the process list under its name, so reap them before any lookup.
 * If SIGCHLD is ignored (elfldr's socket server sets that), there are no
 * zombies and waitpid() just fails with ECHILD.
 **/
static void reap_children(void)
{
    while (waitpid(-1, 0, WNOHANG) > 0)
    {
    }
}

// v1.6.3: how long our server gets after SIGTERM before SIGKILL, when we wait
#define SERVER_TERM_WAIT_MS (5 * 1000)

/**
 * v1.6.3: SIGTERM to our server, which finishes the patch in progress (it
 * resumes the game) and exits. With wait, SIGKILL if it is still running
 * SERVER_TERM_WAIT_MS later. False if a signal could not be sent.
 **/
static bool stop_own_server(const pid_t server, const bool wait)
{
    if (kill(server, SIGTERM) != 0)
    {
        evlog("watcher: SIGTERM to our server pid %d failed (errno %d)", server, errno);
        return false;
    }
    evlog("watcher: SIGTERM sent to our server pid %d", server);
    if (!wait)
    {
        return true;
    }
    for (int waited = 0; waited < SERVER_TERM_WAIT_MS; waited += 100)
    {
        usleep(100 * 1000);
        reap_children();
        if (proc_gone(server))
        {
            return true;
        }
    }
    const int r = kill(server, SIGKILL);
    evlog("watcher: our server pid %d still running after SIGTERM, SIGKILL %s (errno %d)", server, r == 0 ? "sent" : "failed", r == 0 ? 0 : errno);
    return r == 0;
}

/**
 * Stops every "patch-server.elf" that is surely ours (has the OWN_SERVER_MARK
 * or OLD_OWN_SERVER_MARK thread) with stop_own_server(); one without the mark,
 * or that can't be checked, may be ps-patch-system's and is left alone. Walks
 * the whole process list, since findpid() only gives the lowest pid of a name.
 * True only if the list was read, every "patch-server.elf" in it was ours and
 * each one got its signal.
 **/
static bool kill_own_servers(const bool wait)
{
    reap_children();  // an exited server of ours must not show up as one that can't be checked
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t buf_size = 0;
    if (sysctl(mib, 4, 0, &buf_size, 0, 0) || buf_size == 0)
    {
        evlog("watcher: could not list processes (errno %d), not checking our server", errno);
        return false;
    }
    buf_size *= 2;  // processes may appear between the two calls
    uint8_t* buf = (uint8_t*)malloc(buf_size);
    if (!buf)
    {
        return false;
    }
    bool all_ours_stopped = false;
    if (sysctl(mib, 4, buf, &buf_size, 0, 0) == 0)
    {
        all_ours_stopped = true;
        const uint8_t* const end = buf + buf_size;
        for (const uint8_t* ptr = buf; ptr < end;)
        {
            if ((size_t)(end - ptr) < sizeof(struct kinfo_proc))
            {
                break;
            }
            const struct kinfo_proc* ki = (const struct kinfo_proc*)ptr;
            if (ki->ki_structsize <= 0)
            {
                break;
            }
            ptr += ki->ki_structsize;
            if (strncmp(ki->ki_comm, "patch-server.elf", sizeof(ki->ki_comm)) != 0)
            {
                continue;
            }
            const pid_t server = ki->ki_pid;
            const check_result mark = has_own_mark_thread(server);
            if (pps_own_server_action(server, mark) == OWN_SERVER_KILL)
            {
                // ours. After ps-patch-system started this frees the port: its server retries the bind every second
                if (!stop_own_server(server, wait))
                {
                    all_ours_stopped = false;
                }
            }
            else
            {
                all_ours_stopped = false;
                if (mark == CHECK_UNKNOWN)
                {
                    evlog("watcher: could not tell whose patch-server.elf pid %d is, leaving it", server);
                }
            }
        }
    }
    else
    {
        evlog("watcher: could not list processes (errno %d), not checking our server", errno);
    }
    free(buf);
    reap_children();
    return all_ours_stopped;
}

// v1.6.3: set by SIGTERM; the watcher stops our servers and exits
static volatile sig_atomic_t g_sigterm = 0;

static void on_sigterm(int)
{
    g_sigterm = 1;
}

/**
 * v1.6.3: SIGTERM, e.g. from ps5-payload-manager, which sends SIGKILL about
 * 1.5 s later. Tell our servers to stop and exit at once, without waiting for
 * them: each one finishes the patch in progress, resumes its game and exits.
 **/
static void stop_on_sigterm(const bool own_pid_file)
{
    const bool all_stopped = kill_own_servers(false);
    if (own_pid_file)
    {
        unlink(WATCH_PID_FILE);
    }
    evlog("watcher: SIGTERM, %s, exiting", all_stopped ? "our servers were told to stop" : "could not tell every server to stop");
    if (all_stopped)
    {
        // only when it is true: no server of ours is left to patch new games
        notify("watcher: SIGTERM, patch-server.elf told to stop, exiting");
        notify_release(L10N("Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.",
                            "Stopped. The 120 Hz patch will no longer be applied to games you open."));
    }
}

/**
 * v1.6: stays resident after the sub-payloads are spawned. When ps-patch-system
 * starts (its patch-web.elf appears; 120hz-force never runs it), it takes over the
 * process name and port of our server, so 120hz-force tells the user and turns
 * itself off: our server must be gone, then the watcher ends. Nothing of
 * ps-patch-system and no game is touched.
 **/
static void watch_ps_patch_system(void)
{
    const pid_t me = getpid();
    mkdir(BACKUP_DATA_PATCH_PATH, 0777);  // may already exist
    // a newer load takes over by writing its own pid. Only if ours was written
    // and read back: a stale file of another session must not stop us, better
    // two watchers than none.
    bool tracked = false;
    if (FILE* f = fopen(WATCH_PID_FILE, "w"))
    {
        fprintf(f, "%d\n", me);
        fclose(f);
        tracked = read_watch_pid() == me;
    }
    evlog("watcher: pid %d, waiting for ps-patch-system (pid file %s)", me, tracked ? "ok" : "not usable");
    while (1)
    {
        if (!g_sigterm)
        {
            sleep(WATCH_PERIOD_S);  // SIGTERM cuts it short
        }
        if (g_sigterm)
        {
            stop_on_sigterm(tracked && read_watch_pid() == me);
            return;
        }
        reap_children();
        if (tracked)
        {
            const pid_t owner = read_watch_pid();
            if (owner > 0 && owner != me)
            {
                evlog("watcher: a newer 120hz-force watcher (pid %d) took over, exiting", owner);
                return;
            }
        }
        if (findpid("patch-web.elf") > 0)
        {
            break;
        }
    }
    const pps_120hz setting = pps_read_120hz(PPS_SETTINGS_PATH);
    evlog("watcher: ps-patch-system started, its 120Hz setting is %s", setting == PPS_120HZ_ON ? "on" : "off");
    // shown in both variants: the user must know why 120Hz is no longer ours
    notify_(true, 0, "%s", pps_notice(setting, console_lang_id()));
    sleep(OWN_SERVER_GRACE_S);
    kill_own_servers(true);
    if (tracked && read_watch_pid() == me)
    {
        unlink(WATCH_PID_FILE);
    }
    evlog("watcher: exiting");
}

int main()
{
    signal(SIGPIPE, SIG_IGN);
    if (const char* notice = detect_ps_patch_system())
    {
        // touch nothing: both would hook the same functions
        // shown in both variants: the user must know why nothing happened
        notify_(true, 0, "%s", notice);
        return 0;
    }
    stop_old_watcher();
    signal(SIGTERM, on_sigterm);  // v1.6.3: from now on SIGTERM stops our servers too, see stop_on_sigterm()
    notify(
        "start\n"
        "Built: " DATE_TIME "\n");
    const char* argv[] = {"payload.elf", 0};
    const int console_fd = open("/dev/console", O_WRONLY_);  // not enough permission yet, so open it for them
    int pid = 0;
    // start the resident server first so it is listening before shellcore starts notifying.
    argv[0] = basename(patch_server_elf_path);
    func_ret(pid = elfldr_spawn(console_fd, (char* const*)argv, (uint8_t*)patch_server_elf_data, sizeof(patch_server_elf_data)));
    print_load_constexpr(printf, argv[0], pid, sizeof(patch_server_elf_data));
    argv[0] = basename(patch_elf_path);
    func_ret(pid = elfldr_spawn(console_fd, (char* const*)argv, (uint8_t*)patch_elf_data, sizeof(patch_elf_data)));
    print_load_constexpr(printf, argv[0], pid, sizeof(patch_elf_data));
    watch_ps_patch_system();
    return 0;
}
