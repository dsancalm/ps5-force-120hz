#include <stdint.h>
#include <stdbool.h>

#include "../../shared/lang.h"

extern "C"
{
#define NOTIFY_NO_UI_PERROR
#include "../../shared/notify.c"
int shellcode_lang();  // value stub in the prelude, written by patch-server
int sceVideoOutOpen(const uint32_t param_1, const uint32_t param_2, const uint32_t param_3, const void* param_4);
int sceVideoOutConfigureOutput(const uint32_t handle, const uint32_t request_type, const void* param_3, const void* param_4, const void* param_5);
int sceVideoOutIsOutputSupported(const uint32_t handle, const uint32_t request_type, const void* param_3, const void* param_4, const void* param_5);
int sceVideoOutRegisterBuffers(const uint32_t param_1, const uint32_t param_2, const void* param_3, const uint32_t param_4, const void* param_5);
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

static bool print_debug_notify = true;
// Set once 120Hz is on, so that "activated" is shown once per game. Exported since v1.6.4:
// patch-server reads it (__export_g_120hz_on_offset) and shows a notice when such a game closes.
extern "C" __attribute__((visibility("hidden"))) bool __export_g_120hz_on = false;
static bool g_120hz_off_notified = false;  // release build: "not activated" shown once per game

/**
 * Tries to turn 120Hz on for handle. Returns true once it is on.
 * not_supported is set when the system answered that this output does not support
 * 120Hz (IsOutputSupported == 0). An error code (< 0) does not count as an answer.
 * rejected is set when the output supports 120Hz but ConfigureOutput returned an error.
 **/
static bool set120hz(const uint32_t handle, bool* not_supported, bool* rejected)
{
    const uint32_t m120hz = 15;
    const int supported = sceVideoOutIsOutputSupported2(handle, m120hz);
    const bool is_supported = supported > 0;
    *not_supported = supported == 0;
    *rejected = false;
    if (is_supported)
    {
        const int configured = sceVideoOutConfigureOutput2(handle, m120hz);
        unotify(
            "sceVideoOutIsOutputSupported 0x%x\n"
            "sceVideoOutConfigureOutput 0x%x\n",
            supported,
            configured);
        // Release build: one short message per game, only once 120Hz is really on.
        if (configured >= 0 && !__export_g_120hz_on)
        {
            __export_g_120hz_on = true;
            notify_release(L10N_BY(shellcode_lang(), "120hz-force.elf: 120Hz activado en este juego.", "120hz-force.elf: 120Hz on in this game."));
        }
        *rejected = configured < 0;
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
    // First try. It may fail only because the output is not set up yet (or because r is
    // an error code), so it never shows the "not activated" notice.
    bool not_supported = false;
    bool rejected = false;
    set120hz(r, &not_supported, &rejected);
    return r;
}

int __export_sceVideoOutRegisterBuffers_hook(const uint32_t param_1, const uint32_t param_2, const void* param_3, const uint32_t param_4, const void* param_5)
{
    if (print_debug_notify)
    {
        notify_static(FILE_FUNC_LINE);
    }
    // Second try, once the game registers its buffers. The release build tells the user
    // once if 120Hz is still off and the system said that this output does not support
    // it, or rejected it with an error. An error code from IsOutputSupported is not an
    // answer, so nothing is shown (v1.4.1 false notice).
    // If a later call turns 120Hz on, "120Hz activado" is still shown.
    bool not_supported = false;
    bool rejected = false;
    const bool on = set120hz(param_1, &not_supported, &rejected);
    if (!on && !__export_g_120hz_on && (not_supported || rejected) && !g_120hz_off_notified)
    {
        g_120hz_off_notified = true;
        if (rejected)
        {
            notify_release(L10N_BY(shellcode_lang(),
                                   "120hz-force.elf: No se pudo activar 120Hz: la consola lo ha rechazado en este juego.",
                                   "120hz-force.elf: Could not turn on 120Hz: the console rejected it in this game."));
        }
        else
        {
            notify_release(L10N_BY(shellcode_lang(),
                                   "120hz-force.elf: No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa TV, cable y ajustes de video).",
                                   "120hz-force.elf: Could not turn on 120Hz: the system does not allow it now in this game (check TV, cable and video settings)."));
        }
    }
    return sceVideoOutRegisterBuffers(param_1, param_2, param_3, param_4, param_5);
}
}
