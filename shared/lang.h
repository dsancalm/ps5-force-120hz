#pragma once

#include <stdbool.h>
#include <sys/cdefs.h>

/**
 * v1.6.3: user notices are shown in Spanish if it is the console's language, and in
 * English otherwise. The values are those of SCE_SYSTEM_SERVICE_PARAM_ID_LANG in
 * OpenOrbis include/orbis/_types/sys_service.h:55-74, which is the PS4 list. It is
 * not verified that the PS5 uses the same values.
 **/
#define LANG_ID_UNKNOWN -1
#define LANG_ID_SPANISH 3
#define LANG_ID_SPANISH_LA 20

/**
 * Returns true for Spanish (Spain or Latin America). Any other value, even an unknown
 * one, is English. It uses no libc and no data, so that the shellcode can use it too.
 **/
static inline bool lang_is_spanish(const int lang_id)
{
    return lang_id == LANG_ID_SPANISH || lang_id == LANG_ID_SPANISH_LA;
}

__BEGIN_DECLS
/**
 * Returns the console's language (sceSystemServiceParamGetInt), or LANG_ID_UNKNOWN
 * if it can't be read. Requires SceSystemService.
 **/
int console_lang_id(void);
__END_DECLS

// the Spanish or the English text, by language id
#define L10N_BY(lang_id, es, en) (lang_is_spanish(lang_id) ? (es) : (en))
// the Spanish or the English text, by the console's language
#define L10N(es, en) L10N_BY(console_lang_id(), es, en)
