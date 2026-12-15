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
#include "../shared/macro.h"
#include "../shared/memory.h"
#include "../shared/stringid.hpp"

#include "../shared/notify.h"
#include "../shared/proc_rw.h"
#include "../shared/patch_frame_context.h"
#include "patch_reg.hpp"

#include <libgen.h>

#include <arpa/inet.h>
#include <netinet/in.h>

#include <pthread.h>
#include <pthread_np.h>

#include "../shared/my_assert.h"
#include "../shared/sigqueue.h"
#include "../shared/evlog.h"

void run_patch(int signo, pid_t pid);
void watch_120hz_games(void);

static bool quit = false;

/**
 * Callback function invoked by the sigqueue when signals are consumed.
 **/
static void on_signal(const siginfo_t* si)
{
    switch (si->si_signo)
    {
        case SIGUSR2:
        {
            run_patch(si->si_signo, si->si_pid);
            break;
        }
        case SIGTERM:
        {
            // v1.6.3: run_main_thread() returns and the server exits once no patch is in progress
            notify("SIGTERM, exiting after the patch in progress\n");
            evlog("SIGTERM from pid %d, quitting", si->si_pid);
            quit = true;
            break;
        }
    }
}

bool init_main_signals(void)
{
    if (sigqueue_init() != 0)
    {
        evlog("sigqueue_init failed (errno %d)", errno);
        return false;
    }
    if (sigqueue_subscribe(SIGUSR2) != 0 || sigqueue_subscribe(SIGTERM) != 0)
    {
        evlog("sigqueue_subscribe failed (errno %d)", errno);
        return false;
    }
    return true;
}

void run_main_thread(void)
{
    while (!quit)
    {
        int r = 0;
        perror_on_less_zero(r = sigqueue_consume(&on_signal, 5 * 1000), r);
        if (r < 0)
        {
            evlog("sigqueue_consume failed %d, main loop exiting", r);
            break;
        }
        if (!quit)
        {
            watch_120hz_games();  // v1.6.4
        }
    }
    // no sigqueue_fini(): exit_when_idle() exits the process once the patch in
    // progress is done, and until then a SIGUSR2 must not write to a closed fd
}

