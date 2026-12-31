// PC tests for 120hz-force/pps_watch.cpp (v1.6). The CI job "host-tests" builds and
// runs them with g++ and the pugixml from extern/, without the PS5 SDK.

#include "../120hz-force/pps_watch.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures = 0;

#define EXPECT(cond, why)                                          \
    do                                                             \
    {                                                              \
        if (!(cond))                                               \
        {                                                          \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, why); \
            failures++;                                            \
        }                                                          \
    } while (0)

static char dir[] = "/tmp/pps_watch_testXXXXXX";

static const char* settings_with(const char* content)
{
    static char path[256];
    snprintf(path, sizeof(path), "%s/!_settings.xml", dir);
    FILE* f = fopen(path, "w");
    fputs(content, f);
    fclose(f);
    return path;
}

static void test_read_setting(void)
{
    char missing[256];
    snprintf(missing, sizeof(missing), "%s/missing.xml", dir);
    EXPECT(pps_read_120hz(missing) == PPS_120HZ_OFF,
           "no settings file is OFF: ps-patch-system's default, its server reads it the same");

    EXPECT(pps_read_120hz(settings_with("<Settings")) == PPS_120HZ_OFF,
           "a broken file is OFF, like its server (load_file fails -> default)");
    EXPECT(pps_read_120hz(settings_with("<Other apply_120hz_videoout=\"1\"/>")) == PPS_120HZ_OFF,
           "the attribute only counts on the <Settings> node");
    EXPECT(pps_read_120hz(settings_with("<Settings apply_patch_diagnostic=\"1\"/>")) == PPS_120HZ_OFF,
           "another setting turned on must not read as the 120Hz one");

    // the web writes "1"/"0", and pugixml's as_bool only looks at the first character
    const char* on[] = {"1", "true", "True", "yes", "Y"};
    for (const char* v : on)
    {
        char xml[256];
        snprintf(xml, sizeof(xml), "<?xml version=\"1.0\"?>\n<Settings a=\"0\" apply_120hz_videoout=\"%s\" b=\"x\"/>", v);
        EXPECT(pps_read_120hz(settings_with(xml)) == PPS_120HZ_ON, "values its server takes as on must read ON");
    }
    const char* off[] = {"0", "", "no", "false", "2"};
    for (const char* v : off)
    {
        char xml[256];
        snprintf(xml, sizeof(xml), "<Settings apply_120hz_videoout=\"%s\"/>", v);
        EXPECT(pps_read_120hz(settings_with(xml)) == PPS_120HZ_OFF, "values its server takes as off must read OFF");
    }
}

static void test_notice(void)
{
    const char* off = pps_notice(PPS_120HZ_OFF, LANG_ID_SPANISH);
    const char* on = pps_notice(PPS_120HZ_ON, LANG_ID_SPANISH);
    EXPECT(strcmp(off, on) != 0, "the user asked for a different notice when its 120Hz setting is on");
    EXPECT(strstr(off, "Patch VideoOut for 120hz") != 0,
           "with the setting off, the notice must name the setting to turn on");
    EXPECT(strstr(off, "por seguridad") != 0, "with the setting off, 120hz-force says it turns off for safety");
    EXPECT(strstr(on, "ya fuerza los 120 Hz") != 0, "with the setting on, the notice says ps-patch-system already does it");
    // shared/notify.c prefixes PAYLOAD_NAME ": " into a 1024-byte message
    EXPECT(strlen(off) < 900 && strlen(on) < 900, "notices must fit a PS5 notification");

    // v1.6.3: any other language, or one that could not be read, gets English
    const int english[] = {1, LANG_ID_UNKNOWN};
    for (const int lang : english)
    {
        const char* en_off = pps_notice(PPS_120HZ_OFF, lang);
        const char* en_on = pps_notice(PPS_120HZ_ON, lang);
        EXPECT(strstr(en_off, "for safety") != 0 && strstr(en_off, "Patch VideoOut for 120hz") != 0,
               "the English notice with the setting off says the same: off for safety, and the setting to turn on");
        EXPECT(strstr(en_on, "already forces 120 Hz") != 0, "the English notice with the setting on says ps-patch-system already does it");
        EXPECT(strlen(en_off) < 900 && strlen(en_on) < 900, "English notices must fit a PS5 notification too");
    }
    EXPECT(strcmp(pps_notice(PPS_120HZ_OFF, LANG_ID_SPANISH_LA), off) == 0,
           "Latin American Spanish consoles get the Spanish notice");
}

static void test_own_server_mark(void)
{
    // ki_tdname is TDNAMLEN + 1 = 17 bytes, NUL-terminated
    const size_t n = 17;
    EXPECT(sizeof(OWN_SERVER_MARK) <= n && sizeof(OLD_OWN_SERVER_MARK) <= n,
           "a mark longer than TDNAMLEN is cut in ki_tdname and never matches");
    EXPECT(pps_is_own_server_mark(OWN_SERVER_MARK, n), "our server's listener thread is ours");
    EXPECT(strcmp(OLD_OWN_SERVER_MARK, "ps5120hz-srv") == 0,
           "the old mark is the one v1.4 to v1.6.2 shipped: changing it makes their servers look like ps-patch-system's");
    EXPECT(pps_is_own_server_mark("ps5120hz-srv", n),
           "a server of v1.4 to v1.6.2 is ours, so the user is asked to reboot instead of told about ps-patch-system");
    EXPECT(!pps_is_own_server_mark("patch-server.elf", n),
           "the main thread name, which ps-patch-system's server has too, is not our mark");
    EXPECT(!pps_is_own_server_mark("", n), "a thread without a name is not our mark");
    EXPECT(!pps_is_own_server_mark("120hz-force-sr", n) && !pps_is_own_server_mark("ps5120hz-srv2", n),
           "only the exact mark counts, not a prefix or a longer name");
}

static void test_own_launcher(void)
{
    // ki_comm is COMMLEN + 1 = 20 bytes, NUL-terminated
    const size_t n = 20;
    EXPECT(pps_is_own_launcher("120hz-force.elf", n),
           "a server started by our launcher is ours even if its threads can't be read (firmware 14.10), so a second load asks for a reboot");
    EXPECT(pps_is_own_launcher("ps5120hz.elf", n), "and so is one started by the launcher of v1.6 to v1.6.2");
    EXPECT(!pps_is_own_launcher("", n), "a server whose parent is gone may be anyone's");
    EXPECT(!pps_is_own_launcher("ps-patch-system.elf", n) && !pps_is_own_launcher("payload.elf", n) && !pps_is_own_launcher("elfldr.elf", n),
           "another program's server is never taken for ours, because the watcher would kill it");
    EXPECT(!pps_is_own_launcher("120hz-force", n) && !pps_is_own_launcher("120hz-force.elf2", n), "only the exact name counts");
}

static void test_own_server_action(void)
{
    EXPECT(pps_own_server_action(1234, CHECK_YES) == OWN_SERVER_KILL,
           "our server still alive after ps-patch-system started holds its port: kill it");
    EXPECT(pps_own_server_action(1234, CHECK_NO) == OWN_SERVER_LEAVE,
           "a server without our mark is ps-patch-system's own: never kill it");
    EXPECT(pps_own_server_action(1234, CHECK_UNKNOWN) == OWN_SERVER_LEAVE,
           "when we can't tell whose server it is, leave it: it may be theirs");
    EXPECT(pps_own_server_action(-3, CHECK_YES) == OWN_SERVER_LEAVE,
           "findpid errors are negative: no process, nothing to kill");
    EXPECT(pps_own_server_action(0, CHECK_YES) == OWN_SERVER_LEAVE, "pid 0 would signal our own process group");
}

int main(void)
{
    if (!mkdtemp(dir))
    {
        perror("mkdtemp");
        return 2;
    }
    test_read_setting();
    test_notice();
    test_own_server_mark();
    test_own_launcher();
    test_own_server_action();
    char cmd[300];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", dir);
    if (system(cmd) != 0)
    {
        fprintf(stderr, "could not remove %s\n", dir);
    }
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("pps_watch tests passed");
    return 0;
}
