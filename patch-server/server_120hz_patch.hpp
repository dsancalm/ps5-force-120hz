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
#include "../shared/app_metadata.h"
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

namespace patch_120hz
{
extern const uintptr_t g_120hz_on_offset;

struct patch_120hz_context
{
    int m_pid;
    dynlib_info* m_videoout;
    uint32_t m_vo_handle;
    uintptr_t codebase;

    void apply_videoout_hooks();
    void apply_videoout_hooks_for_module(const dynlib_info& scan_mod, uintptr_t open_addr, uintptr_t regbuf_addr) const;
    bool upload_symbols();
    bool install_videoout_shellcode();
    bool run_120hz_videoout_patch();
};
}  // namespace patch_120hz

#endif
