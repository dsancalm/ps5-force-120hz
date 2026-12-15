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

#include "../shared/sys_state.h"
#include "../shared/evlog.h"

extern pid_t g_pid;

void run_elf_user_patch(client_data& read_client);

static bool recv_all(const int fd, void* buf, const size_t len)
{
    uint8_t* p = (uint8_t*)buf;
    size_t got = 0;
    while (got < len)
    {
        const ssize_t n = recv(fd, p + got, len - got, 0);
        if (n < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            return false;
        }
        if (n == 0)
        {
            return false;
        }
        got += (size_t)n;
    }
    return true;
}

static bool send_all(const int fd, const void* buf, const size_t len)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t sent = 0;
    while (sent < len)
    {
        const ssize_t n = send(fd, p + sent, len - sent, 0);
        if (n < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            return false;
        }
        if (n == 0)
        {
            return false;
        }
        sent += (size_t)n;
    }
    return true;
}

/**
 * Log a setup failure; only the first of a streak and then once a minute,
 * so a port held by another process doesn't flood the log.
 **/
static void setup_failed(const char* what, size_t& streak)
{
    const int err = errno;
    if (streak % 60 == 0)
    {
        evlog("server: %s failed (errno %d), retrying every second", what, err);
    }
    if (streak == 0)
    {
        errno = err;
        ui_perror(what, "retrying every second.");
    }
    streak++;
    sleep(1);
}

static void run_server(void)
{
    size_t streak = 0;
    while (1)
    {
        int lfd = 0;
        perror_on_less_zero(lfd = socket(AF_INET, SOCK_STREAM, 0), lfd);
        if (lfd < 0)
        {
            setup_failed("socket", streak);
            continue;
        }
        int opt = 1;
        int r = 0;
        perror_on_less_zero(r = setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)), r);
        struct sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(SERVER_PORT);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        perror_on_less_zero(r = bind(lfd, (struct sockaddr*)&addr, sizeof(addr)), r);
        if (r < 0)
        {
            const int err = errno;
            close(lfd);
            errno = err;
            setup_failed("bind", streak);
            continue;
        }
        perror_on_less_zero(r = listen(lfd, 1), r);
        if (r < 0)
        {
            const int err = errno;
            close(lfd);
            errno = err;
            setup_failed("listen", streak);
            continue;
        }
        evlog("server: listening on port %d", SERVER_PORT);
        streak = 0;
        notify("waiting for connection from shellcore...\n");

        while (1)
        {
            int cfd = 0;
            perror_on_less_zero(cfd = accept(lfd, NULL, NULL), cfd);
            if (cfd < 0)
            {
                if (errno == EINTR)
                {
                    continue;
                }
                break;
            }
            client_data client = {};
            if (!recv_all(cfd, &client, sizeof(client)))
            {
                evlog("server: incomplete client message, ignoring");
                close(cfd);
                continue;
            }
            printf("[" PAYLOAD_NAME "] received pid: %d\n", client.clientPid);
            if (client.clientPid <= 0 || client.clientPid == g_pid)
            {
                evlog("server: ignoring invalid client pid %d", client.clientPid);
                close(cfd);
                continue;
            }
            if (isPatchAllowed())
            {
                run_elf_user_patch(client);
            }
            client.res = client_data::res_okay;
            send_all(cfd, &client, sizeof(client));
            close(cfd);
        }
        evlog("server: accept failed (errno %d), rebinding", errno);
        close(lfd);
        sleep(1);
    }
}

static void* server_thread(void* arg)
{
    pthread_set_name_np(pthread_self(), OWN_SERVER_MARK);  // lets 120hz-force.elf recognise this instance as ours
    (void)arg;
    run_server();
    pthread_exit(0);
    return 0;
}

bool setup_server_thread(void)
{
    pthread_t tid = 0;
    const int r = pthread_create(&tid, 0, server_thread, 0);
    if (r != 0)
    {
        evlog("server: pthread_create failed (%d)", r);
        return false;
    }
    printf("tid 0x%p\n", tid);
    return true;
}
