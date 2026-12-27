// PC tests for shared/ps4_title.h (v1.6.1). is_ps4_title_id decides which games
// 120hz-force leaves alone: they get neither the HFR/VRR bits of the SceShellCore hook
// nor the 120Hz hook of patch-server. is_system_title_id decides which apps
// patch-server leaves alone. Run by tests/run.sh.

#include "../shared/ps4_title.h"

#include <stdio.h>

static int failures = 0;

#define EXPECT(cond, why)                                                 \
    do                                                                    \
    {                                                                     \
        if (!(cond))                                                      \
        {                                                                 \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, why); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

int main(void)
{
    // a PS4 game taken for a PS5 one would get the HFR bits forced on
    const char* ps4[] = {"CUSA00001", "PCJS50000", "PLJM16000", "PLJS00001", "PCAS00001", "PLAS00001", "PCKS00001", "PLKS00001"};
    for (const char* id : ps4)
    {
        EXPECT(is_ps4_title_id(id), id);
    }

    // a PS5 game taken for a PS4 one would lose 120Hz without any warning
    const char* ps5[] = {"PPSA01234", "ECAS00001", "ELAS00001", "ELJM00001"};
    for (const char* id : ps5)
    {
        EXPECT(!is_ps4_title_id(id), id);
    }
    EXPECT(!is_ps4_title_id("PCJM00001"), "PCJM is not a PS4 prefix: only PLJM ends in M");
    EXPECT(!is_ps4_title_id("NPXS40093"), "system apps are not PS4 games");
    EXPECT(!is_ps4_title_id("cusa00001"), "prefixes are upper case only");

    // GetAppInfo can return an empty or short title id, which must never be read past its end
    EXPECT(!is_ps4_title_id(nullptr), "no title id is not PS4");
    EXPECT(!is_ps4_title_id(""), "an empty title id is not PS4");
    EXPECT(!is_ps4_title_id("CUS"), "a 3-character title id is not PS4");

    // a system app taken for a game would get the 120Hz hook and "120Hz activado"
    EXPECT(is_system_title_id("NPXS40093"), "NPXS is a system app");
    // a game taken for a system app would lose 120Hz without any warning
    EXPECT(!is_system_title_id("PPSA01234"), "a PS5 game is not a system app");
    EXPECT(!is_system_title_id("npxs40093"), "prefixes are upper case only");
    EXPECT(!is_system_title_id(nullptr), "no title id is not a system app");
    EXPECT(!is_system_title_id(""), "an empty title id is not a system app");
    EXPECT(!is_system_title_id("NPX"), "a 3-character title id is not a system app");

    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("ps4_title tests passed");
    return 0;
}
