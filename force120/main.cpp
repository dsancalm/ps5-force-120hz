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

extern "C"
{
#include "../shared/debug.h"
#include "../shared/macro.h"
#include <elfldr.h>
}

#include "../shared/notify.h"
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

int main()
{
    signal(SIGPIPE, SIG_IGN);
    notify(
        "%s start\n"
        "Built: " DATE_TIME "\n",
        ELF_NAME);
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
