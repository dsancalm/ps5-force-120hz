#pragma once

#include <stdint.h>
#include <unistd.h>
#define WEB_PORT 23900
#define SERVER_PORT 23916  // WEB_PORT + 16, written as a literal so that xstr(SERVER_PORT) works in notices
static_assert(SERVER_PORT == WEB_PORT + 16, "SERVER_PORT must equal WEB_PORT + 16");
#define SERVER_HOST "127.0.0.1"

// Name of patch-server's listener thread, used as our own mark. ps-patch-system
// runs a process with the same name ("patch-server.elf", which SceShellCore's hook
// looks up), so the launcher tells ours apart by this thread name (see
// 120hz-force/main.cpp). At most 16 characters (TDNAMLEN), or it never matches.
#define OWN_SERVER_MARK "120hz-force-srv"
// The mark of v1.4 to v1.6.2, then called ps5120hz. A server with it is ours too,
// so the launcher asks for a reboot instead of taking it for ps-patch-system.
// It must never be changed.
#define OLD_OWN_SERVER_MARK "ps5120hz-srv"

typedef struct client_data
{
    pid_t clientPid;
    uint32_t appid;
    enum res_code : uint32_t
    {
        res_none = 0,
        res_okay = 1,
    } res;
} client_data;
