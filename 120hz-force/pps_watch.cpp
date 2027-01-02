#include "pps_watch.hpp"

#include <pugixml.hpp>

#include <string.h>

pps_120hz pps_read_120hz(const char* settings_path)
{
    pugi::xml_document doc;
    if (!doc.load_file(settings_path))
    {
        return PPS_120HZ_OFF;
    }
    const pugi::xml_attribute attr = doc.child("Settings").attribute("apply_120hz_videoout");
    if (!attr)
    {
        return PPS_120HZ_OFF;
    }
    return attr.as_bool() ? PPS_120HZ_ON : PPS_120HZ_OFF;
}

const char* pps_notice(pps_120hz setting, int lang_id)
{
    if (setting == PPS_120HZ_ON)
    {
        return L10N_BY(lang_id,
                       "ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.",
                       "ps-patch-system has started and already forces 120 Hz. 120hz-force turns itself off so as not to interfere.");
    }
    return L10N_BY(lang_id,
                   "ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. "
                   "Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).",
                   "ps-patch-system has started. 120hz-force turns itself off for safety. "
                   "If you want 120 Hz, turn it on in ps-patch-system (setting \"Patch VideoOut for 120hz\").");
}

own_server_action pps_own_server_action(pid_t server, check_result is_ours)
{
    if (server > 0 && is_ours == CHECK_YES)
    {
        return OWN_SERVER_KILL;
    }
    return OWN_SERVER_LEAVE;
}

bool pps_is_own_server_mark(const char* tdname, size_t n)
{
    return strncmp(tdname, OWN_SERVER_MARK, n) == 0 || strncmp(tdname, OLD_OWN_SERVER_MARK, n) == 0;
}

bool pps_is_own_launcher(const char* comm, size_t n)
{
    return strncmp(comm, OWN_LAUNCHER_NAME, n) == 0 || strncmp(comm, OLD_WATCH_NAME, n) == 0;
}
