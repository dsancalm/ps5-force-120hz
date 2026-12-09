#pragma once

#include <stdbool.h>
#include <sys/cdefs.h>

/**
 * v1.6.3: user notices come in the console's language when it is Spanish,
 * in English otherwise. Values of SCE_SYSTEM_SERVICE_PARAM_ID_LANG from
 * OpenOrbis include/orbis/_types/sys_service.h:55-74 (the PS4 list; that the
 * PS5 uses the same values is not verified).
 **/
#define LANG_ID_UNKNOWN -1
#define LANG_ID_SPANISH 3
#define LANG_ID_SPANISH_LA 20

/**
 * Spanish (Spain or Latin America) or not. Anything else, an unknown value
 * included, is English. No libc and no data, so the shellcode can use it too.
 **/
static inline bool lang_is_spanish(const int lang_id)
{
    return lang_id == LANG_ID_SPANISH || lang_id == LANG_ID_SPANISH_LA;
}

__BEGIN_DECLS
/**
 * The console's language (sceSystemServiceParamGetInt), or LANG_ID_UNKNOWN
 * if it can't be read. Needs SceSystemService.
 **/
int console_lang_id(void);
__END_DECLS

// the Spanish or the English text, by language id
#define L10N_BY(lang_id, es, en) (lang_is_spanish(lang_id) ? (es) : (en))
// the Spanish or the English text, by the console's language
#define L10N(es, en) L10N_BY(console_lang_id(), es, en)
