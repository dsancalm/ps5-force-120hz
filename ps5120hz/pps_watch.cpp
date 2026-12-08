#include "pps_watch.hpp"

#include <pugixml.hpp>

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

const char* pps_notice(pps_120hz setting)
{
    if (setting == PPS_120HZ_ON)
    {
        return "ps-patch-system se ha activado y ya fuerza los 120 Hz. ps5120hz se desactiva para no interferir.";
    }
    return "ps-patch-system se ha activado. ps5120hz se desactiva por seguridad. "
           "Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).";
}

own_server_action pps_own_server_action(pid_t server, check_result has_own_mark)
{
    if (server > 0 && has_own_mark == CHECK_YES)
    {
        return OWN_SERVER_KILL;
    }
    return OWN_SERVER_LEAVE;
}
