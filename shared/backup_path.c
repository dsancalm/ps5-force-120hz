#include "backup_path.h"

#include <stdbool.h>
#include <stdio.h>

#include "macro.h"
#include "path.h"
#include "stringid.h"

void format_backup_path(const uint32_t fw, const char* file, const char* pattn, const size_t pattn_offset, char* buf, const size_t len)
{
    if (!buf || len == 0)
    {
        return;
    }
    buf[0] = '\0';
    if (!file || !pattn)
    {
        return;
    }
    char pattern_buf[1024 + 1] = {};
    snprintf(pattern_buf, sizeof(pattern_buf), "%s:%zu", pattn, pattn_offset);
    static bool bn_init = false;
    static StringId bn = 0;
    if (!bn_init)
    {
        bn = stringid_l("BACKUP_VER: " dstr(BACKUP_VER), -1);
        bn_init = true;
    }
    const StringId fn = stringid_l(pattern_buf, -1) ^ stringid_l(file, -1) ^ bn;
    snprintf(buf, len, BACKUP_DATA_PATCH_PATH "/fw_0x%08x_0x%08x_v%d_u%d.bin", fw, fn, BACKUP_VER, UPDATE_VER);
}
