#include <stddef.h>
#include <stdint.h>

#include "memory.h"

static int hex_nibble(const char c) noexcept
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }
    return -1;
}

static bool is_ascii_space(const char c) noexcept
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

extern "C" size_t PatternCompile(const char* signature, int16_t* out, const size_t cap)
{
    if (!signature || !out || cap == 0)
    {
        return 0;
    }

    size_t len = 0;
    const char* p = signature;
    while (*p)
    {
        if (is_ascii_space(*p))
        {
            ++p;
            continue;
        }
        if (len >= cap)
        {
            return 0;
        }
        if (*p == '?')
        {
            out[len++] = -1;
            ++p;
            if (*p == '?')
            {
                ++p;
            }
            continue;
        }
        if (!p[1])
        {
            return 0;
        }
        const int hi = hex_nibble(p[0]);
        const int lo = hex_nibble(p[1]);
        if (hi < 0 || lo < 0)
        {
            return 0;
        }
        out[len++] = (int16_t)((hi << 4) | lo);
        p += 2;
    }
    return len;
}

extern "C" uintptr_t PatternScanCompiled(const void* module_base, const uint64_t module_size, const int16_t* pattern, const size_t pattern_len, const uint64_t offset)
{
    if (!module_base || !module_size || !pattern || !pattern_len || pattern_len > module_size)
    {
        return 0;
    }

    const uint8_t* scanBytes = (const uint8_t*)module_base;
    for (uint64_t i = 0; i + pattern_len <= module_size; ++i)
    {
        bool found = true;
        for (size_t j = 0; j < pattern_len; ++j)
        {
            if (pattern[j] != -1 && scanBytes[i + j] != (uint8_t)pattern[j])
            {
                found = false;
                break;
            }
        }
        if (found)
        {
            return (uintptr_t)&scanBytes[i] + offset;
        }
    }
    return 0;
}

extern "C" uintptr_t PatternScan(const void* module_base, const uint64_t module_size, const char* signature, const uint64_t offset)
{
    int16_t pattern[PATTERN_MAX_BYTES];
    const size_t pattern_len = PatternCompile(signature, pattern, PATTERN_MAX_BYTES);
    if (!pattern_len)
    {
        return 0;
    }
    return PatternScanCompiled(module_base, module_size, pattern, pattern_len, offset);
}
