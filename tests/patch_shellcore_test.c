// PC tests for patchGetAppInfoSfo() in patch/patch_shellcore.c: where the call to
// getAppInfoFromDB is looked for. SceShellCore is stopped meanwhile, so a call site
// that an earlier load cached must be used without scanning. The real cache and scan code
// (shared/) runs over a fake SceShellCore and fake files. The CI job "host-tests" runs it.

#include "../patch/patch_shellcore.c"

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

// SceShellCore: [BASE, BASE + SIZE), with eh_frame in its last FRAME_SIZE bytes
#define BASE 0x100000ul
#define SIZE 0x10000ul
#define FRAME_SIZE 0x1000ul
#define FRAME (BASE + SIZE - FRAME_SIZE)
#define SITE 0x5000ul  // where the pattern starts
static uint8_t g_mem[SIZE];
static size_t g_scan_reads = 0;

int userland_copyout_(pid_t pid, intptr_t addr, void* buf, size_t len, const char* user)
{
    (void)pid, (void)user;
    const uintptr_t a = (uintptr_t)addr;
    if (a < BASE || a + len > BASE + SIZE)
    {
        return -1;
    }
    g_scan_reads += len > 8;  // a call is read with 5 bytes; only the scans read more
    memcpy(buf, g_mem + (a - BASE), len);
    return 0;
}

int userland_copyin_(pid_t pid, const void* buf, intptr_t addr, size_t len, const char* user)
{
    (void)pid, (void)user;
    memcpy(g_mem + ((uintptr_t)addr - BASE), buf, len);
    return 0;
}

// the cache files
static struct
{
    char path[MAX_PATH + 1];
    uint8_t data[64];
    size_t len;
} g_files[4];
static size_t g_file_count = 0;

static int find_file(const char* path)
{
    for (size_t i = 0; i < g_file_count; i++)
    {
        if (strcmp(g_files[i].path, path) == 0)
        {
            return (int)i;
        }
    }
    return -1;
}

int file_exists(const char* path)
{
    return find_file(path) >= 0 ? SUCCESS : FAILED;
}

int read_file(const char* path, void* data, const size_t size)
{
    const int i = find_file(path);
    if (i < 0 || g_files[i].len != size)
    {
        return -1;
    }
    memcpy(data, g_files[i].data, size);
    return 0;
}

int write_file(const char* path, const void* data, const size_t size)
{
    snprintf(g_files[g_file_count].path, sizeof(g_files[0].path), "%s", path);
    memcpy(g_files[g_file_count].data, data, size);
    g_files[g_file_count++].len = size;
    return 0;
}

int mkdirs(const char* dir)
{
    (void)dir;
    return 0;
}

uint32_t kernel_get_fw_version(void)
{
    return 0x13600001;
}

int sceKernelUsleep(int us)
{
    (void)us;
    return 0;
}

void notify_(const bool display, const char* user, const char* fmt, ...)
{
    (void)display, (void)user, (void)fmt;
}

// linked by the rest of patch_shellcore.c, not used here
void evlog(const char* fmt, ...) { (void)fmt; abort(); }
int kernel_dynlib_obj(int pid, unsigned int handle, dynlib_obj_t* obj) { (void)pid, (void)handle, (void)obj; abort(); }
int kernel_get_vmem_protection(pid_t pid, intptr_t addr, size_t len) { (void)pid, (void)addr, (void)len; abort(); }
int kernel_mprotect(pid_t pid, intptr_t addr, size_t len, int prot) { (void)pid, (void)addr, (void)len, (void)prot; abort(); }
int write_syms_(const int pid, uint8_t* code, const struct sym_entry* list, const size_t n, const char* user) { (void)pid, (void)code, (void)list, (void)n, (void)user; abort(); }

// The bytes around the call, with 0 in the wildcards except in the call's own target.
// 12.00+ (the fifth pattern): the call is at +22 and the hook takes four arguments.
static const uint8_t kFw12[] = {0x49, 0x8b, 0x55, 0x10, 0x48, 0x8b, 0xbd, 0, 0, 0, 0, 0x48, 0x8b, 0x8d, 0, 0, 0, 0, 0x48, 0x8d, 0x75, 0, 0xe8, 0x10, 0, 0, 0, 0x41, 0x89, 0xc6};
// 7.xx (the second pattern): the call is at +10 and the hook takes three arguments.
static const uint8_t kFw7[] = {0x49, 0x8b, 0x76, 0x10, 0x4c, 0x89, 0xef, 0x4c, 0x89, 0xe2, 0xe8, 0x10, 0, 0, 0, 0x85, 0xc0, 0x0f, 0x89};

// SceShellCore after a reboot: the cache files stay, the hooks don't
static void reboot(const uint8_t* code, const size_t len)
{
    memset(g_mem, 0xcc, sizeof(g_mem));
    memcpy(g_mem + SITE, code, len);
}

static uintptr_t load(bool* four_args)
{
    const patch_frame_context frame = {.frame_base = FRAME, .frame_start = FRAME, .frame_size = FRAME_SIZE};
    const dynlib_info obj = {.obj = {.mapbase = BASE, .mapsize = SIZE}};
    patch_failed = false;
    g_shellcore_needs_reboot = false;
    g_scan_reads = 0;
    *four_args = false;
    return patchGetAppInfoSfo(&frame, &obj, 1, four_args);
}

static void test_second_load_does_not_scan(const uint8_t* code, const size_t len, const uintptr_t call, const bool expected_four_args)
{
    g_file_count = 0;
    bool four_args = false;
    reboot(code, len);
    EXPECT(load(&four_args) == BASE + SITE + call && four_args == expected_four_args, "the first load finds the call by its pattern");
    EXPECT(g_scan_reads > 0 && g_file_count == 1, "the first load scans and caches the call site");

    reboot(code, len);
    EXPECT(load(&four_args) == BASE + SITE + call, "the next load finds the same call");
    EXPECT(four_args == expected_four_args, "the cached call keeps its hook variant: with the wrong one SceShellCore would crash");
    EXPECT(g_scan_reads == 0, "a cached call site is used without scanning the patterns of other firmwares");
}

static void test_hooked_call_asks_for_a_reboot(void)
{
    g_file_count = 0;
    bool four_args = false;
    reboot(kFw12, sizeof(kFw12));
    load(&four_args);
    pid_write_call(1, BASE + SITE + 22, FRAME + 0x100, false);  // the hook of an earlier load
    uint8_t before[SIZE];
    memcpy(before, g_mem, SIZE);

    EXPECT(load(&four_args) == 0 && g_shellcore_needs_reboot, "a call that already jumps into eh_frame asks for a reboot");
    EXPECT(memcmp(before, g_mem, SIZE) == 0, "the cached bytes are not restored over an earlier load's hook");
}

static void test_bad_cache_falls_back_to_the_scan(void)
{
    g_file_count = 0;
    bool four_args = false;
    reboot(kFw12, sizeof(kFw12));
    load(&four_args);
    memset(g_files[0].data, 0xff, sizeof(g_files[0].data));  // an offset outside SceShellCore

    EXPECT(load(&four_args) == BASE + SITE + 22 && four_args, "a damaged cache file does not stop the payload from finding the call");
}

int main(void)
{
    test_second_load_does_not_scan(kFw12, sizeof(kFw12), 22, true);
    test_second_load_does_not_scan(kFw7, sizeof(kFw7), 10, false);
    test_hooked_call_asks_for_a_reboot();
    test_bad_cache_falls_back_to_the_scan();
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("patch_shellcore tests passed");
    return 0;
}
