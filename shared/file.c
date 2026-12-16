#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <dirent.h>

#include <sys/file.h>
#include <fcntl.h>

#include "file.h"
#include "macro.h"

int file_exists(const char* path)
{
    if (access(path, F_OK) == 0)
    {
        return SUCCESS;
    }

    return FAILED;
}

int mkdirs(const char* dir)
{
    if (!dir)
    {
        return FAILED;
    }
    char path[MAX_PATH + 1] = {0};
    snprintf(path, _countof_1(path), "%s", dir);

    char* ptr = strrchr(path, '/');
    if (!ptr || ptr == path)
    {
        return SUCCESS;
    }
    *ptr = 0;
    ptr = path;
    ptr++;
    while (*ptr)
    {
        while (*ptr && *ptr != '/')
        {
            ptr++;
        }

        char last = *ptr;
        *ptr = 0;

        if (file_exists(path) == FAILED)
        {
            if (mkdir(path, 0777) < 0 && errno != EEXIST)
            {
                return FAILED;
            }
            chmod(path, 0777);
        }

        *ptr++ = last;
        if (last == 0)
        {
            break;
        }
    }

    return SUCCESS;
}

int write_file(const char* file_path, const void* data, const size_t size)
{
    if (!file_path || !data)
    {
        return -1;
    }
    const size_t path_len = strlen(file_path);
    if (path_len > SIZE_MAX - sizeof(".tmp.XXXXXX"))
    {
        return -1;
    }
    char* temp = malloc(path_len + sizeof(".tmp.XXXXXX"));
    if (!temp)
    {
        return -1;
    }
    memcpy(temp, file_path, path_len);
    memcpy(temp + path_len, ".tmp.XXXXXX", sizeof(".tmp.XXXXXX"));
    int fd = mkstemp(temp);
    if (fd < 0)
    {
        free(temp);
        return -1;
    }
    FILE* fp = fdopen(fd, "wb");
    if (!fp)
    {
        close(fd);
        unlink(temp);
        free(temp);
        return -1;
    }
    int failed = fwrite(data, 1, size, fp) != size;
    if (!failed && (fflush(fp) != 0 || fsync(fd) != 0))
    {
        failed = 1;
    }
    if (fclose(fp) != 0)
    {
        failed = 1;
    }
    if (!failed && rename(temp, file_path) != 0)
    {
        failed = 1;
    }
    if (failed)
    {
        unlink(temp);
    }
    free(temp);
    return failed ? -1 : 0;
}

int read_file(const char* file_path, void* data, const size_t size)
{
    FILE* fp = 0;
    if (!file_path || !data)
    {
        return -__LINE__;
    }
    fp = fopen(file_path, "rb");
    if (!fp)
    {
        return -__LINE__;
    }
    if (fread(data, 1, size, fp) != size)
    {
        fclose(fp);
        return -__LINE__;
    }
    fclose(fp);
    return 0;
}
