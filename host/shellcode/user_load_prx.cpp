#include <unistd.h>
#include <signal.h>
#include <sys/signal.h>

extern "C"
{
pid_t payload_pid();
unsigned handshake_begin();
unsigned handshake_acked();
int __export_post_prx_load_append_module(const void* param_1, const void* param_2, const void* param_3, const void* param_4, const void* param_5);
int __export_post_prx_load_append_module_hook(const void* param_1, const void* param_2, const void* param_3, const void* param_4, const void* param_5)
{
    const int r = __export_post_prx_load_append_module(param_1, param_2, param_3, param_4, param_5);
    // patch-server stops this process, patches it, writes ack >= seq and then resumes it
    const unsigned seq = handshake_begin();
    for (int i = 0; i < 1000 && (int)(handshake_acked() - seq) < 0; i++)  // ~2 s of the game's running time
    {
        // It is sent again every 100 ms, so a coalesced or lost SIGUSR2 has no effect.
        if (i % 50 == 0 && kill(payload_pid(), SIGUSR2) != 0)
        {
            break;  // patch-server is gone (for example, reloaded with a new pid)
        }
        usleep(2000);
    }
    return r;
}
}
