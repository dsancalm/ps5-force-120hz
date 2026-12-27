// PC tests for the pure helpers of shared/ and host/: sys_state, stringid,
// format_backup_path and host/shellcode_parse.hpp.

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "../host/shellcode_parse.hpp"
#include "../shared/backup_path.h"
#include "../shared/macro.h"
#include "../shared/notify.h"
#include "../shared/stringid.hpp"
#include "../shared/sys_state.h"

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

static int g_fake_sys_state = SYS_STATE_WORKING;
static int g_notify_calls = 0;

extern "C" int sceSystemStateMgrGetCurrentState(void)
{
    return g_fake_sys_state;
}

extern "C" void notify_(const bool, const char*, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    char sink[256];
    vsnprintf(sink, sizeof(sink), fmt, ap);
    va_end(ap);
    g_notify_calls++;
}

static void test_sys_state(void)
{
    EXPECT(strcmp(sys_state_name(SYS_STATE_INVALID), "INVALID_STATE") == 0, "INVALID_STATE");
    EXPECT(strcmp(sys_state_name(SYS_STATE_INITIALIZING), "INITIALIZING") == 0, "INITIALIZING");
    EXPECT(strcmp(sys_state_name(SYS_STATE_SHUTDOWN_ON_GOING), "SHUTDOWN_ON_GOING") == 0, "SHUTDOWN_ON_GOING");
    EXPECT(strcmp(sys_state_name(SYS_STATE_POWER_SAVING), "POWER_SAVING") == 0, "POWER_SAVING");
    EXPECT(strcmp(sys_state_name(SYS_STATE_SUSPEND_ON_GOING), "SUSPEND_ON_GOING") == 0, "SUSPEND_ON_GOING");
    EXPECT(strcmp(sys_state_name(SYS_STATE_MAIN_ON_STANDBY), "MAIN_ON_STANDBY") == 0, "MAIN_ON_STANDBY");
    EXPECT(strcmp(sys_state_name(SYS_STATE_WORKING), "WORKING") == 0, "WORKING");
    EXPECT(strcmp(sys_state_name(12345), "UNKNOWN") == 0, "unknown state");

    EXPECT(!sys_state_allows_patch(SYS_STATE_INITIALIZING), "disallow initializing");
    EXPECT(!sys_state_allows_patch(SYS_STATE_SHUTDOWN_ON_GOING), "disallow shutdown");
    EXPECT(!sys_state_allows_patch(SYS_STATE_POWER_SAVING), "disallow power saving");
    EXPECT(!sys_state_allows_patch(SYS_STATE_SUSPEND_ON_GOING), "disallow suspend");
    EXPECT(!sys_state_allows_patch(SYS_STATE_MAIN_ON_STANDBY), "disallow standby");
    EXPECT(sys_state_allows_patch(SYS_STATE_WORKING), "allow working");
    EXPECT(sys_state_allows_patch(SYS_STATE_INVALID), "allow invalid/unmapped");

    g_fake_sys_state = SYS_STATE_WORKING;
    g_notify_calls = 0;
    EXPECT(isPatchAllowed(), "isPatchAllowed true when WORKING");
    EXPECT(g_notify_calls == 1, "isPatchAllowed logs once");
    g_fake_sys_state = SYS_STATE_SUSPEND_ON_GOING;
    EXPECT(!isPatchAllowed(), "isPatchAllowed false when SUSPEND_ON_GOING");
}

static void test_stringid(void)
{
    static_assert(sid("") == 0x811c9dc5u, "FNV-1a-32 offset basis");
    static_assert(sid("foobar") == 0xbf9cf968u, "FNV-1a-32 standard vector");
    EXPECT(stringid_l("", -1) == sid(""), "empty runtime == constexpr");
    EXPECT(stringid_l("foobar", -1) == sid("foobar"), "foobar runtime == constexpr");
    EXPECT(sid_len("foobar", 3) == sid("foo"), "sid_len truncates");
    EXPECT(sid_startswith("patch-") == sid("patch-"), "sid_startswith excludes NUL");
    EXPECT(sid("patch-server.elf") != sid("patch-web.elf"), "distinct names differ");
}

static void test_backup_path(void)
{
    // null / zero buffer safety
    format_backup_path(0x1360, "f", "90", 0, nullptr, 0);
    char tiny = 'x';
    format_backup_path(0x1360, "f", "90", 0, &tiny, 0);
    EXPECT(tiny == 'x', "len == 0 does not write");

    char p1[256] = {};
    char p2[256] = {};
    char p3[256] = {};
    char p4[256] = {};
    char p5[256] = {};

    p1[0] = 'x';
    format_backup_path(0x1360, nullptr, "90", 0, p1, sizeof(p1));
    EXPECT(p1[0] == '\0', "null file clears buf");
    p1[0] = 'x';
    format_backup_path(0x1360, "f", nullptr, 0, p1, sizeof(p1));
    EXPECT(p1[0] == '\0', "null pattern clears buf");

    format_backup_path(0x1360, "fn", "48 89 e5", 0, p1, sizeof(p1));
    format_backup_path(0x1360, "fn", "48 89 e5", 3, p2, sizeof(p2));
    format_backup_path(0x1360, "fn2", "48 89 e5", 0, p3, sizeof(p3));
    format_backup_path(0x1360, "fn", "48 89 e6", 0, p4, sizeof(p4));
    format_backup_path(0x1200, "fn", "48 89 e5", 0, p5, sizeof(p5));

    EXPECT(p1[0] != '\0', "valid backup path is non-empty");
    EXPECT(strcmp(p1, p2) != 0, "different pattn_offset yields distinct backup path");
    EXPECT(strcmp(p1, p3) != 0, "different file yields distinct backup path");
    EXPECT(strcmp(p1, p4) != 0, "different pattern yields distinct backup path");
    EXPECT(strcmp(p1, p5) != 0, "different fw yields distinct backup path");

    char ver_tag[32];
    snprintf(ver_tag, sizeof(ver_tag), "_v%d_u%d.bin", BACKUP_VER, UPDATE_VER);
    EXPECT(strstr(p1, ver_tag) != nullptr, "backup path embeds BACKUP_VER and UPDATE_VER");

    char again[256] = {};
    format_backup_path(0x1360, "fn", "48 89 e5", 0, again, sizeof(again));
    EXPECT(strcmp(p1, again) == 0, "format_backup_path is deterministic");
}

static void test_shellcode_parse(void)
{
    // directive boundary checks
    EXPECT(scgen::is_directive(".ascii \"hi\"", ".ascii"), ".ascii matches");
    EXPECT(!scgen::is_directive(".asciz \"hi\"", ".ascii"), ".asciz does not match .ascii");
    EXPECT(scgen::is_directive(".asciz \"hi\"", ".asciz"), ".asciz matches");
    EXPECT(scgen::is_directive(".byte\t1", ".byte"), ".byte with tab matches");
    EXPECT(!scgen::is_directive(".bytes 1", ".byte"), ".bytes does not match .byte");
    EXPECT(scgen::is_directive(".zero", ".zero"), "bare directive matches");

    bool is_asciz = false;
    EXPECT(scgen::is_ascii_or_asciz(".asciz \"a\"", &is_asciz) && is_asciz, ".asciz flagged");
    EXPECT(scgen::is_ascii_or_asciz(".ascii \"a\"", &is_asciz) && !is_asciz, ".ascii flagged");
    EXPECT(!scgen::is_ascii_or_asciz(".byte 1", &is_asciz), ".byte rejected");

    // quote-aware sanitization & comment stripping
    EXPECT(scgen::sanitize_asm_line(".zero 5 # pad out original entry point") == ".zero 5",
           "strip comment after .zero");
    EXPECT(scgen::sanitize_asm_line("int3 # inline comment  ") == "int3",
           "strip comment and trailing space");
    EXPECT(scgen::sanitize_asm_line("call foo@PLT # call") == "call foo",
           "strip @PLT outside quotes");
    EXPECT(scgen::sanitize_asm_line("lea rdi, [rip + .L.str.1]") == "lea rdi, [rip + L_.str.1]",
           "replace .L outside quotes");
    EXPECT(scgen::sanitize_asm_line("ns::fn:") == "ns_fn:",
           "replace :: outside quotes");
    EXPECT(scgen::sanitize_asm_line(".addrsig_sym foo") == "#.addrsig_sym foo",
           "comment out .addrsig outside quotes");
    EXPECT(scgen::sanitize_asm_line(".asciz \"a::b .L @PLT # \\\" # \\000 \\\\000\" # tail") ==
               ".asciz \"a::b .L @PLT # \\\" # \\0 \\\\000\"",
           "preserve tokens inside quotes and replace only unescaped \\000");
    EXPECT(scgen::sanitize_asm_line("   # comment only").empty(),
           "comment-only line empties");

    // strict integer list parsing
    std::vector<uint64_t> vals;
    EXPECT(scgen::parse_int_list(".byte 0, 0x10, 255", vals) && vals.size() == 3 &&
               vals[0] == 0 && vals[1] == 0x10 && vals[2] == 255,
           "parse valid .byte list");
    EXPECT(scgen::parse_int_list(".long -1", vals) && vals.size() == 1 && vals[0] == UINT64_MAX,
           "parse negative .long");
    EXPECT(!scgen::parse_int_list(".byte", vals), "reject bare .byte");
    EXPECT(!scgen::parse_int_list(".byte 1, ", vals), "reject trailing comma");
    EXPECT(!scgen::parse_int_list(".byte 1x", vals), "reject trailing garbage");
    EXPECT(!scgen::parse_int_list(".byte foo", vals), "reject symbol");
    EXPECT(!scgen::parse_int_list(".quad 99999999999999999999999999", vals), "reject overflow");

    // strict count and skip fill parsing
    size_t cnt = 0;
    EXPECT(scgen::parse_count_arg(".zero 5", cnt) && cnt == 5, "parse .zero count");
    EXPECT(scgen::parse_count_arg(".skip 0x10, 0x90", cnt) && cnt == 16, "parse .skip count");
    EXPECT(scgen::parse_skip_fill(".skip 0x10, 0x90") == 0x90, "parse .skip fill");
    EXPECT(scgen::parse_skip_fill(".skip 4") == 0x00, "default .skip fill is 0");
    EXPECT(!scgen::parse_count_arg(".zero", cnt), "reject bare .zero");
    EXPECT(!scgen::parse_count_arg(".zero 5 # unstripped", cnt), "reject trailing tokens in count");
    EXPECT(!scgen::parse_count_arg(".zero abc", cnt), "reject non-numeric count");

    // cunescape_content
    std::string err;
    auto bytes = scgen::cunescape_content("A\\n\\t\\0\\x41\\102\\u00e9", err);
    EXPECT(err.empty(), "valid escapes succeed");
    const std::vector<uint8_t> want = {'A', '\n', '\t', 0, 'A', 'B', 0xc3, 0xa9, 0};
    EXPECT(bytes == want, "unescaped bytes match UTF-8 and NUL");

    err.clear();
    scgen::cunescape_content("bad\\", err);
    EXPECT(!err.empty(), "trailing backslash rejected");
    err.clear();
    scgen::cunescape_content("\\777", err);
    EXPECT(!err.empty(), "octal > 0xFF rejected");
    err.clear();
    scgen::cunescape_content("\\x", err);
    EXPECT(!err.empty(), "empty \\x rejected");
    err.clear();
    scgen::cunescape_content("\\uD800", err);
    EXPECT(!err.empty(), "UTF-16 surrogate rejected");

    // collect_prelude_stubs
    const std::string prelude = R"(
        .zero 5 # pad
        __export_entry:
        movabs rax, -1
        jmp rax
        __export_post:
        movabs rax, 0x252
        .byte 0xe9
        kill:
        movabs rax, -1
        jmp rax
        # comment before stub
        shellcode_lang:
        movabs rax, -1 # value stub
        ret
        helper:
        mov eax, 1
        ret
    )";
    const auto stubs = scgen::collect_prelude_stubs(prelude);
    EXPECT(stubs.size() == 2, "only non-export movabs rax, -1 prelude labels collected");
    EXPECT(stubs.count("kill") == 1, "kill collected");
    EXPECT(stubs.count("shellcode_lang") == 1, "shellcode_lang collected");
    EXPECT(stubs.count("__export_entry") == 0, "__export_ excluded");
    EXPECT(stubs.count("__export_post") == 0, "0x252 excluded");
    EXPECT(stubs.count("helper") == 0, "regular instruction excluded");
}

int main(void)
{
    test_sys_state();
    test_stringid();
    test_backup_path();
    test_shellcode_parse();
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("misc tests passed");
    return 0;
}
