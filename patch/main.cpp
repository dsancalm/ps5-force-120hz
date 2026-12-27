#include <sys/types.h>
#include <sys/user.h>
#include <unistd.h>
#include <sys/syscall.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "../shared/debug.h"
#include "../shared/platform_kernel.h"
#include "../shared/dynlib.h"
#include "../shared/memory.h"
#include "../shared/macro.h"
#include "../shared/notify.h"
#include "../shared/lang.h"
#include "../shared/proc.h"

extern "C"
{
extern bool g_shellcore_patched;
extern bool g_shellcore_needs_reboot;
extern int g_console_lang;
void patchShellcore(const pid_t pid);
}

static bool patch_shellcore_cb(const struct kinfo_proc* ki, void*)
{
    if (strncmp(ki->ki_comm, "SceShellCore", sizeof(ki->ki_comm)) == 0)
    {
        patchShellcore(ki->ki_pid);
        return false;
    }
    return true;
}

static int patch_apps(void)
{
    if (proc_foreach(patch_shellcore_cb, 0) != 0)
    {
        perror("proc_foreach");
        return -(__LINE__);
    }
    return 0;
}

static void __attribute__((constructor)) set_thread_name(void)
{
    syscall(SYS_thr_set_name, -1, ELF_NAME);
    puts("set thread name to " ELF_NAME);
}

int main(void)
{
    notify(
        "shellcore patch (%s) start\n"
        "Built: " DATE_TIME "\n",
        ELF_NAME);
    // It is read here because patchShellcore() stops SceShellCore and this call may need it.
    g_console_lang = console_lang_id();
    func_ret(patch_apps());
    if (g_shellcore_patched)
    {
        notify_release(L10N_BY(g_console_lang, "Activo. 120 Hz forzado en los juegos de PS5.", "Active. 120 Hz forced in PS5 games."));
    }
    else if (g_shellcore_needs_reboot)
    {
        notify_release(L10N_BY(g_console_lang, "SceShellCore ya está parcheado por una carga anterior (120hz-force o ps-patch-system). Reinicia la PS5 y carga solo 120hz-force.elf.",
                               "SceShellCore is already patched by an earlier load (120hz-force or ps-patch-system). Reboot the PS5 and load only 120hz-force.elf."));
    }
    else
    {
        notify_release(L10N_BY(g_console_lang, "No se pudo activar (¿firmware no compatible?).", "Could not be activated (unsupported firmware?)."));
    }
    return 0;
}
