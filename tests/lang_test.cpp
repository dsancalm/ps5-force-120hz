// PC tests for shared/lang.h (v1.6.3): the language in which a user notice is shown.
// Run by tests/run.sh.

#include "../shared/lang.h"

#include <stdio.h>
#include <string.h>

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
    // OpenOrbis sys_service.h: 3 Spanish, 20 Spanish (Latin America)
    EXPECT(lang_is_spanish(3), "a console in Spanish (Spain) gets the Spanish notices");
    EXPECT(lang_is_spanish(20), "a console in Latin American Spanish gets the Spanish notices");
    // 0 Japanese, 1 English (US), 2 French, 18 English (UK), 21 Portuguese (Brazil)
    const int others[] = {0, 1, 2, 18, 21};
    for (const int other : others)
    {
        EXPECT(!lang_is_spanish(other), "any other language gets English");
    }
    EXPECT(!lang_is_spanish(LANG_ID_UNKNOWN),
           "a language that can't be read, or a shellcode stub nobody wrote (-1), gets English");
    EXPECT(strcmp(L10N_BY(3, "es", "en"), "es") == 0 && strcmp(L10N_BY(LANG_ID_UNKNOWN, "es", "en"), "en") == 0,
           "L10N_BY picks the text by that rule");
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("lang tests passed");
    return 0;
}
