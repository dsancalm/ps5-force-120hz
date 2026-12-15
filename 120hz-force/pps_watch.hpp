#pragma once

// 120hz-force v1.6: what to do once ps-patch-system has started.
// No PS5-only headers here, so tests/pps_watch_test.cpp builds it on a PC.

#include <sys/types.h>

#include "../shared/lang.h"
#include "../shared/server_data.h"

// Result of a check that can fail: "can't tell" is kept apart from "no".
enum check_result
{
    CHECK_NO = 0,
    CHECK_YES = 1,
    CHECK_UNKNOWN = -1,
};

// ps-patch-system's "Patch VideoOut for 120hz" web setting.
enum pps_120hz
{
    PPS_120HZ_OFF = 0,
    PPS_120HZ_ON = 1,
};

/**
 * Reads apply_120hz_videoout from ps-patch-system's settings file
 * (<Settings apply_120hz_videoout="1"/>). Read only, never written.
 * Same reading as its own server (patch-server/patch_web_xml.cpp upstream):
 * a missing or broken file, a missing node or attribute is OFF, and pugixml's
 * as_bool() decides the value (first character 1 t T y Y is ON).
 **/
pps_120hz pps_read_120hz(const char* settings_path);

// The notice shown when 120hz-force turns itself off because of ps-patch-system,
// in Spanish or English by lang_id (shared/lang.h).
const char* pps_notice(pps_120hz setting, int lang_id);

enum own_server_action
{
    OWN_SERVER_LEAVE = 0,
    OWN_SERVER_KILL = 1,
};

/**
 * What to do with the "patch-server.elf" process found after ps-patch-system
 * started. Its own server kills ours on start (same process name), so this
 * only matters if that kill failed. Kill it only when it is surely ours
 * (it has our OWN_SERVER_MARK thread): without the mark, or when the check
 * failed, it may be ps-patch-system's server.
 **/
own_server_action pps_own_server_action(pid_t server, check_result has_own_mark);

/**
 * True if tdname (a thread name, n bytes at most) is our server's mark:
 * OWN_SERVER_MARK, or OLD_OWN_SERVER_MARK of v1.4 to v1.6.2 (then called
 * ps5120hz), so a server of those versions is ours too.
 **/
bool pps_is_own_server_mark(const char* tdname, size_t n);
