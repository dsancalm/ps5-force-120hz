#pragma once

#include <stdbool.h>

/**
 * ps5-force-120hz v1.5: returns true if title_id is a PS4 title, which is left alone.
 * On PS5 every app, including PS4 ones, goes through the PS5 GetAppInfo hook, so
 * they are told apart by the title_id prefix.
 * PS4 prefixes from https://www.psdevwiki.com/ps4/Game_ID : CUSA, PCJS, PLJM, PLJS.
 * PCAS, PLAS, PCKS and PLKS are PS4 Asia/Korea prefixes not listed there (unverified).
 * None of them is a PS5 prefix (PPSA, ECAS, ELAS, ELJM, see
 * https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs ).
 * It uses no libc and no data, so that the SceShellCore shellcode can use it too.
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
 * ps5-force-120hz v1.6.1: returns true if title_id is a system app (NPXS...), not a game.
 * patch-server leaves them alone, so they get no 120Hz hook and no "120Hz activado".
 * The SceShellCore GetAppInfo hook still sets their HFR/VRR bits, as every tested
 * version has done since v1.0. Changing that requires a test on a PS5.
 * It uses no libc, like is_ps4_title_id.
 **/
static inline bool is_system_title_id(const char* id)
{
    if (!id || !id[0] || !id[1] || !id[2] || !id[3])
    {
        return false;
    }
    return id[0] == 'N' && id[1] == 'P' && id[2] == 'X' && id[3] == 'S';
}
