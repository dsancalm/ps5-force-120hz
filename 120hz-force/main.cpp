// ps5-force-120hz: bundle distributed as a single payload.
//
// This ELF embeds the two sub-payloads of the 120Hz feature and spawns them
// through the Prospero elfldr:
//   * patch-server.elf: resident. Receives new-game notifications from the
//     SceShellCore hook and injects the sceVideoOut 120Hz patch into each game.
//   * patch.elf: runs once. Patches SceShellCore to unlock the kHFR/kVRR app
//     attributes and to notify patch-server on each game launch.
// It then stays resident as a watcher (v1.6, watch_ps_patch_system below).
//
// Derived from illusionyy/ps-patch-system (Apache-2.0); see NOTICE.

#include <stdio.h>
#include <stdint.h>  // this include order is required
#include <unistd.h>  // this include order is required
#include <fcntl.h>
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
#include "../shared/sigqueue.h"
#include "pps_watch.hpp"
#include "utils.hpp"

#include <generated/patch_elf.inc.h>
#include <generated/patch_server_elf.inc.h>

static const char* path_basename(const char* path)
{
    const char* slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static void __attribute__((constructor)) set_thread_name(void)
{
    syscall(SYS_thr_set_name, -1, ELF_NAME);
    puts("set thread name to " ELF_NAME);
}

static check_result port_in_use_addr(const int port, const uint32_t host_addr)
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
    addr.sin_addr.s_addr = htonl(host_addr);
    const int rc = bind(fd, (struct sockaddr*)&addr, sizeof(addr));
    const int err = errno;  // saved before close() can change it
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
 * Returns CHECK_YES if something already listens on 0.0.0.0:port or
 * 127.0.0.1:port (bind fails with EADDRINUSE), CHECK_NO if both are free, and
 * CHECK_UNKNOWN on any other error. SO_REUSEADDR skips TIME_WAIT leftovers.
 * Both addresses are probed to cover wildcard listeners and, on BSD, those
 * bound strictly to loopback.
 **/
static check_result port_in_use(const int port)
{
    const check_result any = port_in_use_addr(port, INADDR_ANY);
    if (any != CHECK_NO)
    {
        return any;
    }
    return port_in_use_addr(port, INADDR_LOOPBACK);
}

static_assert(sizeof(OWN_SERVER_MARK) <= TDNAMLEN + 1, "OWN_SERVER_MARK must fit in ki_tdname");
static_assert(sizeof(OLD_OWN_SERVER_MARK) <= TDNAMLEN + 1, "OLD_OWN_SERVER_MARK must fit in ki_tdname");
static_assert(__builtin_strcmp(ELF_NAME, OWN_LAUNCHER_NAME) == 0, "OWN_LAUNCHER_NAME must be the name that set_thread_name() sets");

static bool own_mark_thread_cb(const struct kinfo_proc* ki, void* arg)
{
    bool* matched = (bool*)arg;
    if (pps_is_own_server_mark(ki->ki_tdname, sizeof(ki->ki_tdname)))
    {
        *matched = true;
        return false;
    }
    return true;
}

struct comm_ctx
{
    pid_t pid;
    char comm[COMMLEN + 1];
};

static bool comm_cb(const struct kinfo_proc* ki, void* arg)
{
    comm_ctx* c = (comm_ctx*)arg;
    if (ki->ki_pid != c->pid)
    {
        return true;
    }
    memcpy(c->comm, ki->ki_comm, sizeof(c->comm));
    return false;
}

/**
 * Returns CHECK_YES if one of the server's threads is named with our mark, the current
 * or the old one (pps_is_own_server_mark). If the threads can't be read, its parent
 * process decides (pps_is_own_launcher). CHECK_UNKNOWN means that neither could tell.
 **/
static check_result is_own_server(const struct kinfo_proc* server)
{
    bool matched = false;
    if (proc_foreach_thread(server->ki_pid, own_mark_thread_cb, &matched) == 0)
    {
        return matched ? CHECK_YES : CHECK_NO;
    }
    const int err = errno;
    comm_ctx parent = {.pid = server->ki_ppid, .comm = ""};
    proc_foreach(comm_cb, &parent);
    evlog("could not read the threads of patch-server.elf pid %d (errno %d, process state %d), its parent is pid %d '%s'", server->ki_pid, err, server->ki_stat, parent.pid, parent.comm);
    return pps_is_own_launcher(parent.comm, sizeof(parent.comm)) ? CHECK_YES : CHECK_UNKNOWN;
}

// ps-patch-system's settings file, see pps_watch.hpp
#define PPS_SETTINGS_PATH USER_PATCH_PATH "/" XML_SETTINGS_FILE

#define NOT_APPLIED_ES " No se aplica nada y se cierra."
#define NOT_APPLIED_EN " Nothing is applied and it closes."

struct detect_ctx
{
    pid_t mypid;
    bool has_web;
    bool has_foreign_server;
    bool has_unknown_server;
    bool has_own_server;
};

static bool detect_proc_cb(const struct kinfo_proc* ki, void* arg)
{
    detect_ctx* c = (detect_ctx*)arg;
    if (ki->ki_pid == c->mypid)
    {
        return true;
    }
    if (strncmp(ki->ki_comm, "patch-web.elf", sizeof(ki->ki_comm)) == 0)
    {
        c->has_web = true;
        return false;  // patch-web.elf always takes priority
    }
    if (strncmp(ki->ki_comm, "patch-server.elf", sizeof(ki->ki_comm)) == 0)
    {
        switch (is_own_server(ki))
        {
            case CHECK_YES:
                c->has_own_server = true;
                break;
            case CHECK_NO:
                c->has_foreign_server = true;
                break;
            case CHECK_UNKNOWN:
                if (!proc_gone(ki->ki_pid))
                {
                    c->has_unknown_server = true;
                }
                break;
        }
    }
    return true;
}

/**
 * Returns the notice to show if ps-patch-system may be running or if
 * 120hz-force was already loaded in this boot (a reboot is needed), or 0 if
 * nothing points to either. The whole process list is walked, not only the
 * lowest pid, so that a foreign patch-server.elf next to our own is never
 * missed. If the process list itself cannot be read, a notice is returned too.
 **/
static const char* detect_ps_patch_system(void)
{
    detect_ctx c = {};
    c.mypid = getpid();
    if (proc_foreach(detect_proc_cb, &c) != 0)
    {
        evlog("detect: could not list processes (errno %d)", errno);
        return L10N("No se pudieron comprobar los procesos activos (¿ps-patch-system?)." NOT_APPLIED_ES,
                    "Could not check running processes (ps-patch-system?)." NOT_APPLIED_EN);
    }
    // ps-patch-system's web UI, which 120hz-force never runs
    if (c.has_web)
    {
        return pps_notice(pps_read_120hz(PPS_SETTINGS_PATH), console_lang_id());
    }
    // A server without our mark belongs to ps-patch-system, to a payload that
    // bundles it, or to ps5120hz (the old name) v1.2 or older, which had no mark.
    if (c.has_foreign_server)
    {
        return L10N("ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf)." NOT_APPLIED_ES,
                    "ps-patch-system (or ps5120hz <= v1.2) is already running (process patch-server.elf)." NOT_APPLIED_EN);
    }
    if (c.has_unknown_server)
    {
        return L10N("No se pudo comprobar de quién es el proceso patch-server.elf (¿ps-patch-system?)." NOT_APPLIED_ES,
                    "Could not check whose process patch-server.elf is (ps-patch-system?)." NOT_APPLIED_EN);
    }
    // A server of ours (current or ps5120hz mark) means that 120hz-force was already
    // loaded in this boot. SceShellCore keeps that load's hooks and the patched-offset
    // cache may be of another version, so a new load only works after a reboot.
    if (c.has_own_server)
    {
        return L10N("120hz-force ya se cargó desde que se encendió la consola (proceso patch-server.elf). Para cargarlo otra vez o actualizarlo, reinicia la PS5 y carga solo 120hz-force.elf." NOT_APPLIED_ES,
                    "120hz-force was already loaded since the console was turned on (process patch-server.elf). To load it again or update it, reboot the PS5 and load only 120hz-force.elf." NOT_APPLIED_EN);
    }
    // The ports are checked in case it runs under other process names. Any program
    // could use them, so the notice only says that the port is taken.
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
    switch (port_in_use(SERVER_PORT))
    {
        case CHECK_NO:
            break;
        case CHECK_YES:
            return L10N("El puerto " xstr(SERVER_PORT) " (el del servidor de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa." NOT_APPLIED_ES,
                        "Port " xstr(SERVER_PORT) " (ps-patch-system's server) is already in use: it may be ps-patch-system or another program." NOT_APPLIED_EN);
        case CHECK_UNKNOWN:
            return L10N("No se pudo comprobar el puerto " xstr(SERVER_PORT) " (¿ps-patch-system activo?)." NOT_APPLIED_ES,
                        "Could not check port " xstr(SERVER_PORT) " (ps-patch-system running?)." NOT_APPLIED_EN);
    }
    return 0;
}

// pid of the running watcher. A newer 120hz-force load takes over by writing its own.
#define WATCH_PID_FILE BACKUP_DATA_PATCH_PATH "/120hz-force-watch.pid"
#define WATCH_PERIOD_S 2
// time given to ps-patch-system's server, which kills ours as it starts
#define OWN_SERVER_GRACE_S 3

// v1.6.3: pid file of OLD_WATCH_NAME (pps_watch.hpp), the watcher of v1.6 to v1.6.2
#define OLD_WATCH_PID_FILE BACKUP_DATA_PATCH_PATH "/ps5120hz-watch.pid"

/**
 * After an update the old watcher would keep running next to ours, because it
 * does not know our pid file. It only sleeps between checks and leaves SIGTERM
 * to its default action, so SIGTERM ends it safely.
 **/
static void stop_old_watcher(void)
{
    const pid_t old = findpid(OLD_WATCH_NAME);
    if (old > 0)
    {
        const int r = kill(old, SIGTERM);
        evlog("old watcher " OLD_WATCH_NAME " pid %d: SIGTERM %s (errno %d)", old, r == 0 ? "sent" : "failed", r == 0 ? 0 : errno);
    }
    // It also exits on its next check when its pid file names another watcher, which
    // covers a watcher that runs under another process name (payload.elf).
    if (FILE* f = fopen(OLD_WATCH_PID_FILE, "w"))
    {
        fprintf(f, "%d\n", getpid());
        fclose(f);
    }
}

/**
 * Returns the pid in the watcher's pid file, or 0 if it can't be read.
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
 * The sub-payloads are our children (elfldr_spawn forks them). Since this
 * process stays alive, a child that exits may stay a zombie until it is reaped:
 * patch.elf right away, patch-server.elf once killed. A zombie still shows up in
 * the process list under its name, so they are reaped before any lookup.
 * If SIGCHLD is ignored (elfldr's socket server sets that), there are no
 * zombies and waitpid() just fails with ECHILD.
 **/
static void reap_children(void)
{
    while (waitpid(-1, 0, WNOHANG) > 0)
    {
    }
}

// v1.6.3: time our server gets between SIGTERM and SIGKILL, when we wait
#define SERVER_TERM_WAIT_MS (5 * 1000)

/**
 * v1.6.3: sends SIGTERM to our server, which finishes the patch in progress,
 * resumes the game and exits. With wait, sends SIGKILL if it is still running
 * SERVER_TERM_WAIT_MS later. Returns false only if a signal could not be sent to
 * a server that is still alive (ESRCH means that it already exited).
 **/
static bool stop_own_server(const pid_t server, const bool wait)
{
    if (kill(server, SIGTERM) != 0)
    {
        if (errno == ESRCH)
        {
            evlog("watcher: our server pid %d already gone before SIGTERM", server);
            return true;
        }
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
    if (r != 0 && errno == ESRCH)
    {
        return true;
    }
    evlog("watcher: our server pid %d still running after SIGTERM, SIGKILL %s (errno %d)", server, r == 0 ? "sent" : "failed", r == 0 ? 0 : errno);
    return r == 0;
}

struct kill_own_ctx
{
    bool wait;
    bool all_ours_stopped;
};

static bool kill_own_cb(const struct kinfo_proc* ki, void* arg)
{
    kill_own_ctx* c = (kill_own_ctx*)arg;
    if (strncmp(ki->ki_comm, "patch-server.elf", sizeof(ki->ki_comm)) != 0)
    {
        return true;
    }
    const pid_t server = ki->ki_pid;
    const check_result mark = is_own_server(ki);
    if (pps_own_server_action(server, mark) == OWN_SERVER_KILL)
    {
        // It is ours. After ps-patch-system started this frees the port, and its server retries the bind every second.
        if (!stop_own_server(server, c->wait))
        {
            c->all_ours_stopped = false;
        }
    }
    else if (mark == CHECK_UNKNOWN && proc_gone(server))
    {
        // it exited between proc_foreach and the thread lookup
    }
    else
    {
        c->all_ours_stopped = false;
        if (mark == CHECK_UNKNOWN)
        {
            evlog("watcher: could not tell whose patch-server.elf pid %d is, leaving it", server);
        }
    }
    return true;
}

/**
 * Stops with stop_own_server() every "patch-server.elf" in the process list that
 * is surely ours (is_own_server()). One that is not, or that can't be checked,
 * may be ps-patch-system's and is left alone. Returns true only if the list was read
 * cleanly, every live "patch-server.elf" in it was ours and each one got its signal
 * (or exited).
 **/
static bool kill_own_servers(const bool wait)
{
    reap_children();  // otherwise an exited server of ours would show up as one that can't be checked
    kill_own_ctx c = {.wait = wait, .all_ours_stopped = true};
    if (proc_foreach(kill_own_cb, &c) != 0)
    {
        evlog("watcher: could not list processes (errno %d), not checking our server", errno);
        c.all_ours_stopped = false;
    }
    reap_children();
    return c.all_ours_stopped;
}

// v1.6.3: set by SIGTERM, after which the watcher stops our servers and exits
static volatile sig_atomic_t g_sigterm = 0;
static bool g_use_sigqueue = false;

static void on_sigterm_event(const siginfo_t* si)
{
    if (si->si_signo == SIGTERM)
    {
        g_sigterm = 1;
    }
}

static void on_sigterm_fallback(int)
{
    g_sigterm = 1;
}

static void setup_sigterm(void)
{
    // sigqueue (self-pipe + poll) is preferred because it avoids a check-then-sleep
    // race against the ~1.5 s SIGKILL timeout of ps5-payload-manager.
    if (sigqueue_init() == 0 && sigqueue_subscribe(SIGTERM) == 0)
    {
        g_use_sigqueue = true;
        return;
    }
    evlog("watcher: sigqueue unavailable (errno %d), falling back to sigaction", errno);
    sigqueue_fini();
    struct sigaction sa = {};
    sa.sa_handler = on_sigterm_fallback;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;  // without SA_RESTART, so that sleep wakes promptly
    sigaction(SIGTERM, &sa, 0);
}

/**
 * v1.6.3: handles SIGTERM, sent for example by ps5-payload-manager, which sends
 * SIGKILL about 1.5 s later. Our servers are told to stop and we exit at once,
 * without waiting for each one to finish its patch, resume its game and exit.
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
        // shown only when it is true: no server of ours is left to patch new games
        notify("watcher: SIGTERM, patch-server.elf told to stop, exiting");
        notify_release(L10N("Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.",
                            "Stopped. The 120 Hz patch will no longer be applied to games you open."));
    }
}

/**
 * v1.6: stays resident after the sub-payloads are spawned. When ps-patch-system
 * starts (its patch-web.elf appears, which 120hz-force never runs), it takes over
 * the process name and port of our server. 120hz-force then tells the user and
 * turns itself off: it makes sure that our server is gone and the watcher ends.
 * Nothing in ps-patch-system or in any game is modified.
 **/
static void watch_ps_patch_system(void)
{
    const pid_t me = getpid();
    mkdir(BACKUP_DATA_PATCH_PATH, 0777);  // it may already exist
    // A newer load takes over by writing its own pid. This is checked only if ours
    // was written and read back, because a stale file of another session must not
    // stop us. Two watchers are better than none.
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
            if (g_use_sigqueue)
            {
                if (sigqueue_consume(&on_sigterm_event, WATCH_PERIOD_S * 1000) < 0)
                {
                    evlog("watcher: sigqueue_consume failed (errno %d)", errno);
                    sleep(WATCH_PERIOD_S);
                }
            }
            else
            {
                sleep(WATCH_PERIOD_S);  // interrupted by SIGTERM
            }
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
        const pid_t web_pid = findpid("patch-web.elf");
        if (web_pid > 0)
        {
            break;
        }
        if (web_pid < -1)
        {
            evlog("watcher: could not check for patch-web.elf (errno %d)", errno);
        }
    }
    const pps_120hz setting = pps_read_120hz(PPS_SETTINGS_PATH);
    evlog("watcher: ps-patch-system started, its 120Hz setting is %s", setting == PPS_120HZ_ON ? "on" : "off");
    // shown in both variants, so that the user knows why 120Hz is no longer ours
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
        // Nothing is modified, because both would hook the same functions. The notice is
        // shown in both variants, so that the user knows why nothing happened.
        notify_(true, 0, "%s", notice);
        return 0;
    }
    stop_old_watcher();
    setup_sigterm();  // v1.6.3: from this point SIGTERM stops our servers too (see stop_on_sigterm())
    notify(
        "start\n"
        "Built: " DATE_TIME "\n");
    const char* argv[] = {"payload.elf", 0};
    const int console_fd = open("/dev/console", O_WRONLY);  // the sub-payloads don't have enough permission yet, so it is opened for them
    if (console_fd < 0)
    {
        evlog("could not open /dev/console (errno %d), spawning without redirected stdio", errno);
    }
    // The resident server starts first, so that it is listening before SceShellCore starts notifying.
    argv[0] = path_basename(patch_server_elf_path);
    int server_pid = 0;
    func_ret(server_pid = elfldr_spawn(console_fd, (char* const*)argv, (uint8_t*)patch_server_elf_data, sizeof(patch_server_elf_data)));
    print_load_constexpr(printf, argv[0], server_pid, sizeof(patch_server_elf_data));
    if (server_pid <= 0)
    {
        evlog("failed to spawn %s (ret %d)", argv[0], server_pid);
        if (console_fd >= 0)
        {
            close(console_fd);
        }
        notify("failed to spawn %s (ret %d)", argv[0], server_pid);
        notify_release(L10N("No se pudo activar (error al iniciar patch-server.elf).",
                            "Could not be activated (failed to start patch-server.elf)."));
        return 1;
    }
    argv[0] = path_basename(patch_elf_path);
    int patch_pid = 0;
    func_ret(patch_pid = elfldr_spawn(console_fd, (char* const*)argv, (uint8_t*)patch_elf_data, sizeof(patch_elf_data)));
    print_load_constexpr(printf, argv[0], patch_pid, sizeof(patch_elf_data));
    if (console_fd >= 0)
    {
        close(console_fd);
    }
    if (patch_pid <= 0)
    {
        evlog("failed to spawn %s (ret %d), stopping server pid %d", argv[0], patch_pid, server_pid);
        stop_own_server(server_pid, true);
        kill_own_servers(true);
        notify("failed to spawn %s (ret %d)", argv[0], patch_pid);
        notify_release(L10N("No se pudo activar (error al iniciar patch.elf).",
                            "Could not be activated (failed to start patch.elf)."));
        return 1;
    }
    watch_ps_patch_system();
    return 0;
}
