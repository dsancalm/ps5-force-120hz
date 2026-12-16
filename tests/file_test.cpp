#include "../shared/file.h"

#include <initializer_list>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool fail_write = false;
static bool fail_close = false;
static bool fail_sync = false;
static bool fail_rename = false;
extern "C" size_t __real_fwrite(const void*, size_t, size_t, FILE*);
extern "C" int __real_fclose(FILE*);
extern "C" int __real_fsync(int);
extern "C" int __real_rename(const char*, const char*);
extern "C" size_t __wrap_fwrite(const void* p, size_t size, size_t count, FILE* f)
{
    return fail_write ? 0 : __real_fwrite(p, size, count, f);
}
extern "C" int __wrap_fclose(FILE* f)
{
    const int result = __real_fclose(f);
    if (fail_close) { errno = EIO; return EOF; }
    return result;
}
extern "C" int __wrap_fsync(int fd)
{
    if (fail_sync) { errno = EIO; return -1; }
    return __real_fsync(fd);
}
extern "C" int __wrap_rename(const char* a, const char* b)
{
    if (fail_rename) { errno = EIO; return -1; }
    return __real_rename(a, b);
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main()
{
    char dir[] = "/tmp/backup-file-test.XXXXXX";
    CHECK(mkdtemp(dir));
    char path[256];
    snprintf(path, sizeof(path), "%s/backup", dir);
    const char old_data[] = "original";
    const char new_data[] = "new data";
    char readback[sizeof(old_data)] = {};
    CHECK(write_file(path, old_data, sizeof(old_data)) == 0);
    for (bool* failure : {&fail_write, &fail_sync, &fail_close, &fail_rename})
    {
        *failure = true;
        CHECK(write_file(path, new_data, sizeof(new_data)) != 0);
        *failure = false;
        CHECK(read_file(path, readback, sizeof(readback)) == 0);
        CHECK(memcmp(readback, old_data, sizeof(old_data)) == 0);
    }
    CHECK(write_file(path, new_data, sizeof(new_data)) == 0);
    CHECK(read_file(path, readback, sizeof(readback)) == 0);
    CHECK(memcmp(readback, new_data, sizeof(new_data)) == 0);
    CHECK(unlink(path) == 0);
    CHECK(rmdir(dir) == 0); // also checks no temporary files were left behind
    puts("file tests passed");
}
