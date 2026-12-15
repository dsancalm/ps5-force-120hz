#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/signal.h>

#include "../../shared/stringid.hpp"

#include "../../shared/server_data.h"
#include "../../shared/app_info.h"
#include "../../shared/app_metadata.h"
#include "../../shared/notify.h"
#include "../../shared/lang.h"

#include "../../shared/debug.h"

#include <arpa/inet.h>
#include <netinet/in.h>

extern "C" int sceKernelGetProcessName(int pid, char* buf, const size_t nbuf);
extern "C" int shellcode_lang();  // a value stub in the prelude, written by patch.elf

static bool shellcode_send_all(const int fd, const void* buf, const size_t len)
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

static bool shellcode_recv_all(const int fd, void* buf, const size_t len)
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

static void send_signal_to_payload(client_data& data)
{
    size_t retry = 0;
    const size_t max_retry = 15;

    for (; retry < max_retry; retry += 1)
    {
        int fd = 0;
        perror_on_less_zero(fd = socket(AF_INET, SOCK_STREAM, 0), fd);
        if (fd < 0)
        {
            ui_perror("socket", "failed to open socket, maybe not valid permission?");
            return;
        }
        struct sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(SERVER_PORT);
        inet_pton(AF_INET, SERVER_HOST, &addr.sin_addr);
        int r = 0;
        perror_on_less_zero(r = connect(fd, (struct sockaddr*)&addr, sizeof(addr)), r);
        if (r < 0)
        {
            printf("[shellcore] server not up, retrying...\n");
            close(fd);
            usleep(200 * 1000);
            continue;
        }

        if (!shellcode_send_all(fd, &data, sizeof(data)))
        {
            printf("[shellcore] failed to send client data, retrying...\n");
            close(fd);
            usleep(200 * 1000);
            continue;
        }
        data.res = client_data::res_none;
        if (shellcode_recv_all(fd, &data, sizeof(data)))
        {
            const uint32_t res = data.res;
            printf("[shellcore] received: %d\n", res);
            if (res == client_data::res_okay)
            {
                printf("[shellcore] server said okay!\n");
            }
        }
        else
        {
            printf("[shellcore] incomplete response from server\n");
        }
        close(fd);
        break;
    }
    if (retry == max_retry)
    {
        unotify(FUNC_LINE ": timed out waiting for payload server.\nclient pid %d", data.clientPid);
        notify_release(L10N_BY(shellcode_lang(),
                               "120hz-force.elf: Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.",
                               "120hz-force.elf: No response, 120Hz not applied. Load the payload again."));
    }
}

struct config
{
    pid_t clientPid;
};

static bool ignore_procname(const pid_t pid)
{
    char cmd[32] = {};
    sceKernelGetProcessName(pid, cmd, sizeof(cmd));
    switch (sid(cmd))
    {
        case sid("payload.elf"):  // PS5
        case sid("Payload"):      // PS4, nyaaa, why the fuck is it different?
                                  // i'm not insane right? nya
                                  // https://github.com/ps5-payload-dev/elfldr/blob/699e8bcff03e91e8d6ca6eba281af25c5a58d8c2/socksrv.c#L219
                                  // sets by argv[0], https://github.com/ps5-payload-dev/elfldr/blob/699e8bcff03e91e8d6ca6eba281af25c5a58d8c2/elfldr.c#L704
                                  // https://github.com/ps4-payload-dev/elfldr/blob/b3ee49746cb9f3464e8dc75ec6387e8408558b8a/elfldr.c#L587
        {
            printf("ignoring %s process %d\n", cmd, pid);
            return true;
        }
        default:
        {
            break;
        }
    }
    return false;
}

static int patch_apps(config* param_3)
{
    const pid_t clientPid = param_3->clientPid;
    if (ignore_procname(clientPid))
    {
        return 0;
    }
    int mib[4] = {};
    mib[0] = CTL_KERN;
    mib[1] = KERN_PROC;
    mib[2] = KERN_PROC_PROC;
    // mib[3] = 0;
    size_t buf_size = 0;
    uint8_t* buf = 0;

    for (int attempt = 0; attempt < 3; attempt++)
    {
        buf_size = 0;
        if (sysctl(mib, _countof(mib), NULL, &buf_size, NULL, 0) || buf_size == 0)
        {
            perror("sysctl");
            return -(__LINE__);
        }
        const size_t alloc_size = buf_size * 2;
        if (alloc_size < buf_size || !(buf = (uint8_t*)malloc(alloc_size)))
        {
            perror("malloc");
            return -(__LINE__);
        }
        buf_size = alloc_size;
        if (sysctl(mib, _countof(mib), buf, &buf_size, NULL, 0) == 0)
        {
            break;
        }
        const int err = errno;
        free(buf);
        buf = 0;
        if (err != ENOMEM)
        {
            errno = err;
            perror("sysctl");
            return -(__LINE__);
        }
    }
    if (!buf)
    {
        return -(__LINE__);
    }
    app_info_t appinfo = {};
    sceKernelGetAppInfo(clientPid, &appinfo);
    const uint8_t* const end = buf + buf_size;
    for (uint8_t* ptr = buf; ptr < end;)
    {
        if ((size_t)(end - ptr) < sizeof(struct kinfo_proc))
        {
            break;
        }
        struct kinfo_proc* ki = (struct kinfo_proc*)ptr;
        if (ki->ki_structsize <= 0 || (size_t)ki->ki_structsize > (size_t)(end - ptr))
        {
            break;
        }
        ptr += ki->ki_structsize;

        bool okay = false;
        switch (sid(ki->ki_comm))
        {
            case sid("patch-server.elf"):
            {
                client_data data = {};
                data.clientPid = clientPid;
                data.appid = appinfo.app_id;
                printf("shellcore sending to server: pid %d appid 0x%x\n", data.clientPid, data.appid);
                send_signal_to_payload(data);
                okay = true;
                break;
            }
        }
        if (okay)
        {
            break;
        }
    }

    free(buf);
    return 0;
}

extern "C"
{
int onNewProcess_original(void* param_1, void* param_2, config* param_3);

int __export_onNewProcess_hook(void* param_1, void* param_2, config* param_3)
{
    printf("onNewProcess_hook called! param_3->clientPid: %d\n", param_3 ? param_3->clientPid : -1);
    const int r = onNewProcess_original(param_1, param_2, param_3);
    if (param_3 && patch_apps(param_3) == 0)
    {
        puts("patch_apps(param_3) okay!");
    }
    return r;
}
}
