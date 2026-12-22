#pragma once

#if defined(__PROSPERO__)

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/mman.h>

#include "../shared/platform_kernel.h"

#include "../shared/dynlib.h"
#include "../shared/debug.h"
#include "../shared/server_data.h"
#include "../shared/app_info.h"
#include "../shared/macro.h"
#include "../shared/memory.h"
#include "../shared/stringid.hpp"

#include "../shared/notify.h"
#include "../shared/proc_rw.h"
#include "../shared/patch_frame_context.h"
#include "../shared/shellcode_symbol.h"
#include "patch_reg.hpp"

#include <libgen.h>

#include <arpa/inet.h>
#include <netinet/in.h>

#include <pthread.h>
#include <pthread_np.h>

#include "../shared/my_assert.h"
#include "../shared/import_slots.h"

#include <vector>

namespace patch_120hz
{
extern const uintptr_t g_120hz_on_offset;

constexpr size_t kHookedImports = 2;  // sceVideoOutOpen, sceVideoOutRegisterBuffers

// a module of the game and where it keeps the addresses of the hooked imports
struct hfr_module
{
    uintptr_t mapbase;
    bool scanned;  // its whole memory was already searched (slow, only as a fallback)
    std::vector<import_slot> slots;
};

struct patch_120hz_context
{
    int m_pid;
    dynlib_info* m_videoout;
    uint32_t m_vo_handle;
    uintptr_t codebase;
    uintptr_t targets[kHookedImports];  // the real functions

    bool resolve_targets();
    size_t hook_module(const dynlib_info& mod, hfr_module& state) const;
    bool upload_symbols();
    bool install_videoout_shellcode();

private:
    size_t write_slots(const hfr_module& state) const;
    void scan_slots(const dynlib_info& mod, hfr_module& state) const;
};
}  // namespace patch_120hz

#endif
