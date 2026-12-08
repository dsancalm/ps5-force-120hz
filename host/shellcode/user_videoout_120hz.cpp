#include <stdint.h>
#include <stdbool.h>

extern "C"
{
#include "../../shared/notify.c"
int sceVideoOutOpen(const uint32_t param_1, const uint32_t param_2, const uint32_t param_3, const void* param_4);
int sceVideoOutSetFlipRate(const uint32_t param_1, const uint32_t param_2);
int sceVideoOutConfigureOutput(const uint32_t handle, const uint32_t request_type, const void* param_3, const void* param_4, const void* param_5);
int sceVideoOutIsOutputSupported(const uint32_t handle, const uint32_t request_type, const void* param_3, const void* param_4, const void* param_5);
int sceVideoOutRegisterBuffers(const uint32_t param_1, const uint32_t param_2, const void* param_3, const uint32_t param_4, const void* param_5);
// vdec for big collection
// but really, i should fix the game and not the module
int sceVideodec2CreateDecoder(const void* param_1, const void* param_2, const void* param_3);
int sceVideodec2DeleteDecoder(const void* param_1);
}

// wrapper for unused fields
static int sceVideoOutIsOutputSupported2(const uint32_t h, const uint32_t r)
{
    return sceVideoOutIsOutputSupported(h, r, 0, 0, 0);
}
static int sceVideoOutConfigureOutput2(const uint32_t h, const uint32_t r)
{
    return sceVideoOutConfigureOutput(h, r, 0, 0, 0);
}

bool g_isBigCollection = false;
static bool print_debug_notify = true;
static uint32_t g_handle = 0;
static bool g_120hz_on = false;            // release build: "activated" shown once per game
static bool g_120hz_off_notified = false;  // release build: "not activated" shown once per game

/**
 * Tries to turn 120Hz on for handle. Returns true once it is on.
 * not_supported is set when the system answered that this output cannot do
 * 120Hz (IsOutputSupported == 0); an error code (< 0) is not taken as an answer.
 **/
static bool set120hz(const uint32_t handle, bool* not_supported)
{
    const uint32_t m120hz = 15;
    const int supported = sceVideoOutIsOutputSupported2(handle, m120hz);
    const bool is_supported = supported > 0;
    *not_supported = supported == 0;
    if (is_supported)
    {
        const int configured = sceVideoOutConfigureOutput2(handle, m120hz);
        unotify(
            "sceVideoOutIsOutputSupported 0x%x\n"
            "sceVideoOutConfigureOutput 0x%x\n",
            supported,
            configured);
        // release build: one short message per game, only once 120Hz is really on.
        if (configured >= 0 && !g_120hz_on)
        {
            g_120hz_on = true;
            notify_release("ps5120hz.elf: 120Hz activado en este juego.");
        }
        return configured >= 0;
    }
    unotify(
        "sceVideoOutIsOutputSupported returned 0x%x\n"
        "%s",
        supported,
        is_supported ? "maybe your display is supported." : "is shellcore patched or display supported?");
    return false;
}

extern "C"
{
int __export_sceVideoOutOpen_hook(const uint32_t param_1, const uint32_t param_2, const uint32_t param_3, const void* param_4)
{
    const int r = sceVideoOutOpen(param_1, param_2, param_3, param_4);
    if (print_debug_notify)
    {
        unotify("sceVideoOutOpen 0x%x", r);
    }
    g_handle = r;
    // first try: may fail only because the output is not set up yet
    // (or r is an error code), so it never shows the "not activated" notice
    bool not_supported = false;
    set120hz(r, &not_supported);
    return r;
}

int __export_sceVideoOutRegisterBuffers_hook(const uint32_t param_1, const uint32_t param_2, const void* param_3, const uint32_t param_4, const void* param_5)
{
    if (print_debug_notify)
    {
        notify(FILE_FUNC_LINE);
    }
    // try again once the game registers its buffers. The release build tells the
    // user once if 120Hz is still off and the system said this output cannot do
    // it; an error code is not an answer, so it stays silent (v1.4.1 false notice).
    // If a later call turns 120Hz on, "120Hz activado" is still shown.
    bool not_supported = false;
    const bool on = set120hz(param_1, &not_supported);
    if (!on && !g_120hz_on && not_supported && !g_120hz_off_notified)
    {
        g_120hz_off_notified = true;
        notify_release("ps5120hz.elf: No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa TV, cable y ajustes de video).");
    }
    return sceVideoOutRegisterBuffers(param_1, param_2, param_3, param_4, param_5);
}

// Big collection fix, it should be possible to run video decoder at arbitrary rate
// but I didn't bother looking into it
int __export_sceVideodec2CreateDecoder_hook(const void* param_1, const void* param_2, const void* param_3)
{
    if (print_debug_notify)
    {
        notify(FILE_FUNC_LINE);
    }
    // half rate vsync, 120hz to 60hz
    if (g_isBigCollection)
    {
        sceVideoOutSetFlipRate(g_handle, 1);
    }
    return sceVideodec2CreateDecoder(param_1, param_2, param_3);
}

int __export_sceVideodec2DeleteDecoder_hook(const void* param_1)
{
    if (print_debug_notify)
    {
        notify(FILE_FUNC_LINE);
    }
    if (g_isBigCollection)
    {
        // reset to full rate vsync
        sceVideoOutSetFlipRate(g_handle, 0);
    }
    return sceVideodec2DeleteDecoder(param_1);
}
}
