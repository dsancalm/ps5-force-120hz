// PC tests for host/shellcode/shellcore_attribute.cpp: which bits the GetAppInfo hook
// turns on in the attributes of a game. The real hook runs over a fake answer from
// GetAppInfo. Run by tests/run.sh.

#include "../shared/shellcore_attr.h"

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

static const size_t kAttrOffset = 0x214;  // firmware 13.00 and above
static uint32_t g_param = 0;              // ATTRIBUTE3 as the game ships it

extern "C" uint32_t shellcode_fw()
{
    return 0x13600001;
}

extern "C" int __export_GetAppInfoHook(const char*, const void*, const void*, const void* info)
{
    attr a = {};
    a.ATTRIBUTE3.v = g_param;
    memcpy((uint8_t*)info + kAttrOffset, &a, sizeof(a));
    return 0;
}

extern "C" int __export_PS5_GetAppInfoHook2(const char* title_id, const void*, const void*, uintptr_t pInfo);

static uint32_t launch(const char* title_id, const uint32_t param)
{
    alignas(8) uint8_t info[0x400] = {};
    g_param = param;
    __export_PS5_GetAppInfoHook2(title_id, nullptr, nullptr, (uintptr_t)info);
    attr a = {};
    memcpy(&a, info + kAttrOffset, sizeof(a));
    return a.ATTRIBUTE3.v;
}

int main(void)
{
    EXPECT(launch("PPSA02530", 0x14) == 0x40054, "a game without HFR or VRR gets both, or it stays at 60 Hz");
    EXPECT(launch("PPSA26344", 0x480044) == 0x480044, "a game with VRR type B keeps only that one: the system rejects both together (0x4c0044)");
    EXPECT(launch("PPSA26344", 0x480004) == 0x480044, "a game with VRR type B still gets HFR");
    EXPECT(launch("CUSA00900", 0x14) == 0x14, "a PS4 game is left alone");
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("shellcore_attribute tests passed");
    return 0;
}
