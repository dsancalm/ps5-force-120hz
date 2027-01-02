// PC tests for host/shellcode/user_videoout_120hz.cpp: what the release build tells the
// user when a game opens the video output. The real hooks run over fake answers from
// sceVideoOut. Run by tests/run.sh.

#include "../host/shellcode/user_videoout_120hz.cpp"

#include <stdio.h>
#include <string>
#include <vector>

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

static int g_supported = 1;
static int g_configured = 0;
static int g_lang = LANG_ID_UNKNOWN;
static std::vector<std::string> g_shown;

extern "C"
{
int shellcode_lang()
{
    return g_lang;
}
int sceVideoOutOpen(const uint32_t, const uint32_t, const uint32_t, const void*)
{
    return 1;
}
int sceVideoOutConfigureOutput(const uint32_t, const uint32_t, const void*, const void*, const void*)
{
    return g_configured;
}
int sceVideoOutIsOutputSupported(const uint32_t, const uint32_t, const void*, const void*, const void*)
{
    return g_supported;
}
int sceVideoOutRegisterBuffers(const uint32_t, const uint32_t, const void*, const uint32_t, const void*)
{
    return 0;
}
int sceKernelSendNotificationRequest(int, SceNotificationRequest* req, size_t, int)
{
    g_shown.push_back(req->Message);
    return 0;
}
}

static const int kRejected = (int)0x80290016;  // issue 28, firmware 14.23

static void new_game(const int supported, const int configured)
{
    __export_g_120hz_on = false;
    g_120hz_off_notified = false;
    g_shown.clear();
    g_supported = supported;
    g_configured = configured;
}

static void open_output()
{
    __export_sceVideoOutOpen_hook(0, 0, 0, nullptr);
}

static void register_buffers()
{
    __export_sceVideoOutRegisterBuffers_hook(1, 0, nullptr, 0, nullptr);
}

static bool shown(const size_t i, const char* text)
{
    return i < g_shown.size() && g_shown[i].find(text) != std::string::npos;
}

int main(void)
{
    new_game(1, kRejected);
    open_output();
    EXPECT(g_shown.empty(), "the first try can fail because the output is not set up yet, so it says nothing");
    register_buffers();
    EXPECT(g_shown.size() == 1 && shown(0, "the console rejected it"), "a rejected 120Hz must be told, or the user thinks that it is on");
    register_buffers();
    EXPECT(g_shown.size() == 1, "a game that registers buffers again does not repeat the notice");
    g_configured = 0;
    register_buffers();
    EXPECT(g_shown.size() == 2 && shown(1, "120Hz on"), "if 120Hz turns on later, the user is told");

    g_lang = LANG_ID_SPANISH;
    new_game(1, kRejected);
    register_buffers();
    EXPECT(g_shown.size() == 1 && shown(0, "la consola lo ha rechazado"), "a console in Spanish gets the notice in Spanish");
    g_lang = LANG_ID_UNKNOWN;

    new_game(1, 0);
    open_output();
    g_configured = kRejected;
    register_buffers();
    EXPECT(g_shown.size() == 1 && shown(0, "120Hz on"), "with 120Hz already on, a later error is not a failure to turn it on");

    new_game(0, kRejected);
    register_buffers();
    EXPECT(g_shown.size() == 1 && shown(0, "check TV, cable"), "an output without 120Hz is the user's TV or cable, not a rejection");

    new_game(kRejected, kRejected);
    register_buffers();
    EXPECT(g_shown.empty(), "an error while checking the output is not an answer (v1.4.1 false notice)");

    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("videoout_notice tests passed");
    return 0;
}
