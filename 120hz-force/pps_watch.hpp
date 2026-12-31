#pragma once

// 120hz-force v1.6: what to do once ps-patch-system has started.
// It includes no PS5-only headers, so that tests/pps_watch_test.cpp builds it on a PC.

#include <sys/types.h>

#include "../shared/lang.h"
#include "../shared/server_data.h"

// Result of a check that can fail. "Can't tell" is kept apart from "no".
enum check_result
{
    CHECK_NO = 0,
    CHECK_YES = 1,
    CHECK_UNKNOWN = -1,
};

// Process name of our launcher, which stays running as the watcher, and its name in v1.6 to v1.6.2.
#define OWN_LAUNCHER_NAME "120hz-force.elf"
#define OLD_WATCH_NAME "ps5120hz.elf"

// The "Patch VideoOut for 120hz" setting of ps-patch-system's web UI.
enum pps_120hz
{
    PPS_120HZ_OFF = 0,
    PPS_120HZ_ON = 1,
};

/**
 * Reads apply_120hz_videoout from ps-patch-system's settings file
 * (<Settings apply_120hz_videoout="1"/>), which is never written. The value is
 * read as its own server does (patch-server/patch_web_xml.cpp upstream): a
 * missing or broken file, node or attribute is OFF, and pugixml's as_bool()
 * decides the value (ON if the first character is 1 t T y Y).
 **/
pps_120hz pps_read_120hz(const char* settings_path);

// Returns the notice shown when 120hz-force turns itself off because of
// ps-patch-system, in Spanish or English by lang_id (shared/lang.h).
const char* pps_notice(pps_120hz setting, int lang_id);

enum own_server_action
{
    OWN_SERVER_LEAVE = 0,
    OWN_SERVER_KILL = 1,
};

/**
 * Decides what to do with the "patch-server.elf" process found after
 * ps-patch-system started. Its own server kills ours on start (same process
 * name), so this only matters if that kill failed. The process is killed only
 * when it is surely ours (it has our OWN_SERVER_MARK thread, or our launcher started
 * it). Otherwise, or when the check failed, it may be ps-patch-system's server.
 **/
own_server_action pps_own_server_action(pid_t server, check_result is_ours);

/**
 * Returns true if tdname (a thread name of n bytes at most) is our server's mark:
 * OWN_SERVER_MARK, or the OLD_OWN_SERVER_MARK of v1.4 to v1.6.2 (then called
 * ps5120hz), since a server of those versions is ours too.
 **/
bool pps_is_own_server_mark(const char* tdname, size_t n);

/**
 * Returns true if comm (a process name of n bytes at most) is our launcher's. It decides
 * whose a "patch-server.elf" is when its thread names can't be read, as on firmware
 * 14.10: ours was started by our launcher, which stays running as the watcher.
 **/
bool pps_is_own_launcher(const char* comm, size_t n);
