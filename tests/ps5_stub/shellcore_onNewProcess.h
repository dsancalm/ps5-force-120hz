#pragma once
// replacement for the header that host/ generates, with only what patch/patch_shellcore.c uses
#include <stdint.h>

static const uint8_t shellcode[64] = {0};
enum
{
    __error_offset,
    __export_GetAppInfoHook_offset,
    __export_PS5_GetAppInfoHook2_offset,
    __export_PS5_GetAppInfoHook_offset,
    __export_onNewProcess_hook_offset,
    __inet_pton_offset,
    close_offset,
    connect_offset,
    free_offset,
    htons_offset,
    malloc_offset,
    memset_offset,
    onNewProcess_original_offset,
    perror_offset,
    printf_offset,
    puts_offset,
    recv_offset,
    sceKernelGetAppInfo_offset,
    sceKernelGetProcessName_offset,
    sceKernelSendNotificationRequest_offset,
    send_offset,
    shellcode_fw_offset,
    shellcode_lang_offset,
    socket_offset,
    strerror_offset,
    strlen_offset,
    strncpy_offset,
    sysctl_offset,
    usleep_offset,
    vsnprintf_offset,
};
