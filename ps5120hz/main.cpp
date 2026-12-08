// ps5-force-120hz — single-payload bundle.
//
// This ELF embeds the two sub-payloads of the 120Hz feature and spawns them
// through the Prospero elfldr:
//   * patch-server.elf — resident; receives new-game notifications from the
//     SceShellCore hook and injects the sceVideoOut 120Hz patch into each game.
//   * patch.elf        — one-shot; patches SceShellCore to (a) unlock the
//     kHFR/kVRR app attributes and (b) notify patch-server on each game launch.
//
// Derived from illusionyy/ps-patch-system (Apache-2.0); see NOTICE.

#include <stdio.h>
#include <stdint.h>  // need this order nya
#include <unistd.h>  // need this order nya
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

extern "C"
{
#include "../shared/debug.h"
#include "../shared/macro.h"
#include <elfldr.h>
}

#include "../shared/notify.h"
#include "../shared/proc.h"
#include "../shared/server_data.h"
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
 * True if something already listens on 0.0.0.0:port (bind fails with EADDRINUSE).
 * SO_REUSEADDR only skips TIME_WAIT leftovers; it does not allow binding next to a listener.
 **/
static bool port_in_use(const int port)
{
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        return false;
    }
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    const bool in_use = bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0 && errno == EADDRINUSE;
    close(fd);
    return in_use;
}

/**
 * True if one of pid's threads is named name. The listing is the
 * KERN_PROC_PID | KERN_PROC_INC_THREAD sysctl: one kinfo_proc per thread.
 **/
static_assert(sizeof(OWN_SERVER_MARK) <= TDNAMLEN + 1, "OWN_SERVER_MARK must fit in ki_tdname");

static bool has_thread_named(const pid_t pid, const char* name)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID | KERN_PROC_INC_THREAD, pid};
    size_t buf_size = 0;
    if (sysctl(mib, 4, 0, &buf_size, 0, 0) || buf_size == 0)
    {
        return false;
    }
    buf_size *= 2;  // threads may appear between the two calls
    uint8_t* buf = (uint8_t*)malloc(buf_size);
    if (!buf)
    {
        return false;
    }
    bool found = false;
    if (sysctl(mib, 4, buf, &buf_size, 0, 0) == 0)
    {
        for (uint8_t* ptr = buf; ptr < buf + buf_size && !found;)
        {
            const struct kinfo_proc* ki = (const struct kinfo_proc*)ptr;
            found = strncmp(ki->ki_tdname, name, sizeof(ki->ki_tdname)) == 0;
            ptr += ki->ki_structsize;
        }
    }
    free(buf);
    return found;
}

/**
 * Returns what gave a running ps-patch-system away, or 0 if none was found.
 * Our own server is also "patch-server.elf" (SceShellCore's hook finds it by
 * that name), so it is told apart by its OWN_SERVER_MARK listener thread.
 **/
static const char* detect_ps_patch_system(void)
{
    // ps-patch-system's web UI; ps5120hz never runs it
    if (findpid("patch-web.elf") > 0)
    {
        return "patch-web.elf";
    }
    // a server without our mark: ps-patch-system, a payload that bundles it,
    // or ps5120hz v1.2 or older (those had no mark)
    const pid_t server = findpid("patch-server.elf");
    if (server > 0 && !has_thread_named(server, OWN_SERVER_MARK))
    {
        return "patch-server.elf";
    }
    // its ports, in case it runs under other process names
    if (port_in_use(WEB_PORT))
    {
        return "port " xstr(WEB_PORT);
    }
    if (server <= 0 && port_in_use(SERVER_PORT))
    {
        return "port 23916";
    }
    return 0;
}

int main()
{
    signal(SIGPIPE, SIG_IGN);
    if (const char* found = detect_ps_patch_system())
    {
        // touch nothing: both would hook the same functions
        // shown in both variants: the user must know why nothing happened
        notify_(true, 0, "ps-patch-system (o ps5120hz <= v1.2) ya está activo (%s). No se aplica nada y se cierra.", found);
        return 0;
    }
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
    return 0;
}
