#include <stdint.h>

#include "lang.h"

// libSceSystemService. No header of the SDK declares it; this is the signature
// OpenOrbis uses on the PS4 (not verified on the PS5).
int sceSystemServiceParamGetInt(int param_id, int32_t* value);

#define SCE_SYSTEM_SERVICE_PARAM_ID_LANG 1

int console_lang_id(void)
{
    int32_t lang = LANG_ID_UNKNOWN;
    if (sceSystemServiceParamGetInt(SCE_SYSTEM_SERVICE_PARAM_ID_LANG, &lang) != 0)
    {
        return LANG_ID_UNKNOWN;
    }
    return lang;
}
