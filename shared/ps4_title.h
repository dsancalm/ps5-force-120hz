#pragma once

#include <stdbool.h>

/**
 * ps5-force-120hz v1.5: true if title_id is a PS4 title, which we leave alone.
 * On PS5 every app, PS4 ones included, goes through the PS5 GetAppInfo hook,
 * so the title_id prefix is how we tell them apart.
 * PS4 prefixes from https://www.psdevwiki.com/ps4/Game_ID : CUSA, PCJS, PLJM, PLJS.
 * PCAS, PLAS, PCKS and PLKS are PS4 Asia/Korea prefixes not listed there (unverified);
 * none of them is a PS5 prefix (PPSA, ECAS, ELAS, ELJM, see
 * https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs ).
 * No libc and no data, so the shellcore shellcode can use it too.
 **/
static inline bool is_ps4_title_id(const char* id)
{
    if (!id || !id[0] || !id[1] || !id[2] || !id[3])
    {
        return false;
    }
    const char a = id[0], b = id[1], c = id[2], d = id[3];
    if (a == 'C' && b == 'U' && c == 'S' && d == 'A')
    {
        return true;
    }
    // PCAS PCJS PCKS PLAS PLJM PLJS PLKS
    if (a == 'P' && (b == 'C' || b == 'L'))
    {
        if ((c == 'A' || c == 'K') && d == 'S')
        {
            return true;
        }
        if (c == 'J' && (d == 'S' || (b == 'L' && d == 'M')))
        {
            return true;
        }
    }
    return false;
}

/**
 * ps5-force-120hz v1.6.1: true if title_id is a system app (NPXS...), not a game.
 * patch-server leaves them alone, so no 120Hz hook and no "120Hz activado" in them.
 * The SceShellCore GetAppInfo hook still sets their HFR/VRR bits, as every tested
 * version did since v1.0; changing that needs a test on a PS5.
 * No libc, like is_ps4_title_id.
 **/
static inline bool is_system_title_id(const char* id)
{
    if (!id || !id[0] || !id[1] || !id[2] || !id[3])
    {
        return false;
    }
    return id[0] == 'N' && id[1] == 'P' && id[2] == 'X' && id[3] == 'S';
}
