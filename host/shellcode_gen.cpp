#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

#include <keystone/keystone.h>
#include <Zydis/Zydis.h>

#include "../shared/macro.h"
#include "shellcode_parse.hpp"

struct InsnRecord
{
    std::string label;
    std::string mnemonic;
    std::vector<uint8_t> bytes;
    uint64_t addr;
};

struct OffsetEntry
{
    std::string label;
    size_t offset;
};

static std::string fmt_bytes(const std::vector<uint8_t>& b)
{
    std::ostringstream os;
    os << std::hex << std::setfill('0');
    for (auto byte : b)
    {
        os << "0x" << std::setw(2) << static_cast<int>(byte) << ", ";
    }
    return os.str();
}

static std::string readFile(const std::string& path)
{
    std::ifstream f(path);
    if (!f.is_open())
    {
        throw std::runtime_error("Cannot open file: " + path);
    }
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

static int build_usercode(std::string& prelude, std::string& body)
{
    prelude = R"(
    __export_post_prx_load_append_module:
    movabs rax, 0x252
    .byte 0xe9
    .long 0
    int3 # if failed to write, then raise execption nya
    payload_pid:
    movabs rax, -1
    ret
    kill:
    movabs rax, -1
    jmp rax
    usleep:
    movabs rax, -1
    jmp rax
    # returns the new request number
    handshake_begin:
    mov eax, 1
    lock xadd dword ptr [rip + __export_handshake_req], eax
    inc eax
    ret
    handshake_acked:
    mov eax, dword ptr [rip + __export_handshake_ack]
    ret
    # magic, req, ack: read and written by patch-server
    # the magic is "1KSH": patch-server writes only if it is present
    # no .align here: pad until __export_handshake_offset % 4 == 0, so lock xadd is not a split lock
    # (patch_signal.cpp checks it with a static_assert)
    .byte 0, 0
    __export_handshake:
    .long 0x48534b31
    __export_handshake_req:
    .long 0
    __export_handshake_ack:
    .long 0
)";
    try
    {
        body = readFile("user_load_prx_ps4.txt");
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return -__LINE__;
    }
    return 0;
}

static int build_shellcore(std::string& prelude, std::string& body)
{
    prelude = R"(
.zero 5 # pad out original entry point
onNewProcess_original:
movabs rax, -1
jmp rax
sysctl:
movabs rax, -1
jmp rax
malloc:
movabs rax, -1
jmp rax
free:
movabs rax, -1
jmp rax
sceKernelGetAppInfo:
movabs rax, -1
jmp rax
puts:
movabs rax, -1
jmp rax
usleep:
movabs rax, -1
jmp rax
memset:
movabs rax, -1
jmp rax
vsnprintf:
movabs rax, -1
jmp rax
printf:
movabs rax, -1
jmp rax
strlen:
movabs rax, -1
jmp rax
sceKernelSendNotificationRequest:
movabs rax, -1
jmp rax
perror:
movabs rax, -1
jmp rax
sceKernelGetProcessName:
movabs rax, -1
jmp rax
__export_GetAppInfoHook:
.zero 5
socket:
movabs rax, -1
jmp rax
htons:
movabs rax, -1
jmp rax
connect:
movabs rax, -1
jmp rax
close:
movabs rax, -1
jmp rax
recv:
movabs rax, -1
jmp rax
send:
movabs rax, -1
jmp rax
__inet_pton:
movabs rax, -1
jmp rax
__error:
movabs rax, -1
jmp rax
strerror:
movabs rax, -1
jmp rax
strncpy:
movabs rax, -1
jmp rax
# returns the firmware version (kernel_get_fw_version()); patch.elf writes it
shellcode_fw:
movabs rax, -1
ret
# returns the console's language id; patch.elf writes it, -1 (not written) is English
shellcode_lang:
movabs rax, -1
ret
)";
    try
    {
        body = readFile("shellcore_ps4.txt");
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return -__LINE__;
    }
    return 0;
}

static int build_videoout(std::string& prelude, std::string& body)
{
    prelude = R"(
sceVideoOutOpen:
movabs rax, -1
jmp rax
sceVideoOutConfigureOutput:
movabs rax, -1
jmp rax
sceVideoOutIsOutputSupported:
movabs rax, -1
jmp rax
sceVideoOutRegisterBuffers:
movabs rax, -1
jmp rax
memset:
movabs rax, -1
jmp rax
vsnprintf:
movabs rax, -1
jmp rax
strlen:
movabs rax, -1
jmp rax
printf:
movabs rax, -1
jmp rax
sceKernelSendNotificationRequest:
movabs rax, -1
jmp rax
strerror:
movabs rax, -1
jmp rax
strncpy:
movabs rax, -1
jmp rax
# returns the console's language id; patch-server writes it, -1 (not written) is English
shellcode_lang:
movabs rax, -1
ret
)";
    try
    {
        body = readFile("user_videoout_120hz_ps5.txt");
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return -__LINE__;
    }
    return 0;
}

static bool emit_data_record(const std::string& cur_label,
                             const std::string& line,
                             const unsigned char* full_enc,
                             const size_t full_size,
                             const uint64_t og_addr,
                             const size_t n,
                             size_t& byte_off,
                             std::vector<InsnRecord>& records)
{
    if (byte_off + n > full_size)
    {
        std::cerr << "ERROR: directive overruns buffer at line: " << line << "\n";
        return false;
    }
    InsnRecord r;
    r.label = cur_label;
    r.mnemonic = line;
    r.bytes.assign(full_enc + byte_off, full_enc + byte_off + n);
    r.addr = og_addr + byte_off;
    records.push_back(std::move(r));
    byte_off += n;
    return true;
}

static int build_code(const std::string& prelude, const std::string& body, const char* file)
{
    const size_t numspaces = 0;
    constexpr uint64_t OG_ADDR = 0x0;
    constexpr int MOVABS_IMM_OFF = 2;

    const std::unordered_set<std::string> prelude_stubs = scgen::collect_prelude_stubs(prelude);

    std::vector<std::string> lines;
    std::string code;
    for (const std::string& raw : scgen::split_lines(prelude + "\n" + body))
    {
        if (raw.empty() || raw[0] == '#')
        {
            continue;
        }
        const std::string sanitized = scgen::sanitize_asm_line(raw);
        if (sanitized.empty() || sanitized[0] == '#')
        {
            continue;
        }
        lines.push_back(sanitized);
        code += sanitized;
        code.push_back('\n');
    }

    {
        std::ofstream out(std::string(file) + ".gen.txt");
        out << code;
    }

    ks_engine* ks = nullptr;
    if (ks_open(KS_ARCH_X86, KS_MODE_64, &ks) != KS_ERR_OK)
    {
        std::cerr << "ks_open failed\n";
        return 1;
    }

    unsigned char* raw_enc = nullptr;
    size_t full_size = 0, full_stat = 0;
    if (ks_asm(ks, code.c_str(), OG_ADDR, &raw_enc, &full_size, &full_stat) != KS_ERR_OK)
    {
        std::cerr << "ks_asm failed: " << ks_strerror(ks_errno(ks)) << "\n";
        ks_close(ks);
        return 1;
    }
    ks_close(ks);

    std::unique_ptr<unsigned char, decltype(&ks_free)> enc_guard(raw_enc, &ks_free);
    const unsigned char* full_enc = enc_guard.get();

    ZydisDecoder decoder;
    ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64);

    std::vector<InsnRecord> records;
    std::string cur_label;
    size_t byte_off = 0;

    for (const std::string& line : lines)
    {
        if (scgen::is_label(line))
        {
            cur_label = scgen::label_name(line);
            continue;
        }

        bool is_asciz_dir = false;
        if (scgen::is_ascii_or_asciz(line, &is_asciz_dir))
        {
            const size_t q1 = line.find('"');
            const size_t q2 = line.rfind('"');
            if (q1 == std::string::npos || q1 == q2)
            {
                std::cerr << "ERROR: malformed string directive at line: " << line << "\n";
                return EXIT_FAILURE;
            }
            const std::string content = line.substr(q1 + 1, q2 - q1 - 1);
            std::string err;
            std::vector<uint8_t> raw = scgen::cunescape_content(content, err);
            if (!err.empty())
            {
                std::cerr << "ERROR: .asciz/.ascii unescape failed (" << err
                          << ") at line: " << line << "\n";
                return EXIT_FAILURE;
            }
            if (!is_asciz_dir && !raw.empty())
            {
                raw.pop_back();
            }
            if (!emit_data_record(cur_label, line, full_enc, full_size, OG_ADDR, raw.size(), byte_off, records))
            {
                return EXIT_FAILURE;
            }
            continue;
        }

        if (scgen::is_directive(line, ".zero"))
        {
            size_t n = 0;
            if (!scgen::parse_count_arg(line, n))
            {
                std::cerr << "ERROR: malformed .zero directive at line: " << line << "\n";
                return EXIT_FAILURE;
            }
            if (n > 0 && !emit_data_record(cur_label, line, full_enc, full_size, OG_ADDR, n, byte_off, records))
            {
                return EXIT_FAILURE;
            }
            continue;
        }

        if (scgen::is_directive(line, ".skip"))
        {
            size_t n = 0;
            if (!scgen::parse_count_arg(line, n))
            {
                std::cerr << "ERROR: malformed .skip directive at line: " << line << "\n";
                return EXIT_FAILURE;
            }
            const uint8_t fill = scgen::parse_skip_fill(line);
            if (n > 0)
            {
                if (byte_off + n > full_size)
                {
                    std::cerr << "ERROR: .skip overruns buffer at line: " << line << "\n";
                    return EXIT_FAILURE;
                }
                for (size_t i = 0; i < n; ++i)
                {
                    if (full_enc[byte_off + i] != fill)
                    {
                        std::cerr << "ERROR: .skip fill mismatch at offset 0x"
                                  << std::hex << (byte_off + i) << "\n";
                        return EXIT_FAILURE;
                    }
                }
                emit_data_record(cur_label, line, full_enc, full_size, OG_ADDR, n, byte_off, records);
            }
            continue;
        }

        size_t elem_size = 0;
        if (scgen::is_directive(line, ".byte"))
        {
            elem_size = 1;
        }
        else if (scgen::is_directive(line, ".word"))
        {
            elem_size = 2;
        }
        else if (scgen::is_directive(line, ".long"))
        {
            elem_size = 4;
        }
        else if (scgen::is_directive(line, ".quad"))
        {
            elem_size = 8;
        }
        if (elem_size > 0)
        {
            std::vector<uint64_t> vals;
            if (!scgen::parse_int_list(line, vals))
            {
                std::cerr << "ERROR: malformed integer directive at line: " << line << "\n";
                return EXIT_FAILURE;
            }
            if (!emit_data_record(cur_label, line, full_enc, full_size, OG_ADDR, vals.size() * elem_size, byte_off, records))
            {
                return EXIT_FAILURE;
            }
            continue;
        }

        if (byte_off >= full_size)
        {
            std::cerr << "ERROR: ran out of bytes at source line: " << line << "\n";
            return EXIT_FAILURE;
        }

        ZydisDecodedInstruction insn;
        ZydisDecodedOperand ops[ZYDIS_MAX_OPERAND_COUNT];
        if (!ZYAN_SUCCESS(ZydisDecoderDecodeFull(
                &decoder,
                full_enc + byte_off,
                full_size - byte_off,
                &insn,
                ops)))
        {
            std::cerr << "ERROR: Zydis decode failed at offset 0x" << std::hex
                      << byte_off << " source: " << line << "\n";
            return EXIT_FAILURE;
        }

        InsnRecord r;
        r.label = cur_label;
        r.mnemonic = line;
        r.bytes.assign(full_enc + byte_off, full_enc + byte_off + insn.length);
        r.addr = OG_ADDR + byte_off;
        records.push_back(std::move(r));
        byte_off += insn.length;
    }

    if (byte_off != full_size)
    {
        std::cerr << "ERROR: consumed " << std::dec << byte_off
                  << " bytes but full_enc has " << full_size << "\n";
        return EXIT_FAILURE;
    }

    std::vector<OffsetEntry> offsets;
    std::unordered_set<std::string> emitted_stubs;

    for (const auto& r : records)
    {
        if (r.label.rfind("__export_", 0) == 0)
        {
            const bool exists = std::find_if(offsets.begin(), offsets.end(), [&](const auto& o)
                                             { return o.label == r.label; }) != offsets.end();
            if (!exists)
            {
                offsets.push_back({r.label, static_cast<size_t>(r.addr - OG_ADDR)});
            }
        }
        // 64-bit immediate offsets are only recorded for known prelude stubs (`movabs rax, -1` = 48 b8 ...)
        if (r.bytes.size() == 10 && r.bytes[0] == 0x48 && r.bytes[1] == 0xb8 &&
            prelude_stubs.count(r.label) && !emitted_stubs.count(r.label))
        {
            uint64_t imm = 0;
            std::memcpy(&imm, r.bytes.data() + MOVABS_IMM_OFF, sizeof(imm));
            if (static_cast<int64_t>(imm) == -1)
            {
                offsets.push_back({r.label, static_cast<size_t>(r.addr - OG_ADDR) + MOVABS_IMM_OFF});
                emitted_stubs.insert(r.label);
            }
        }
    }

    if (emitted_stubs.size() != prelude_stubs.size())
    {
        for (const auto& name : prelude_stubs)
        {
            if (!emitted_stubs.count(name))
            {
                std::cerr << "ERROR: prelude stub not found in assembled bytes: " << name << "\n";
            }
        }
        return EXIT_FAILURE;
    }

    std::ofstream out(file);
    if (!out)
    {
        char e[1024 + 1] = {};
        snprintf(e, _countof_1(e), "perror %s", file);
        std::perror(e);
        return 1;
    }

    const std::string indent(numspaces, ' ');
    out << "// clang-format off\n";
    out << std::hex;
    for (const auto& e : offsets)
    {
        out << indent << "static const unsigned long " << e.label
            << "_offset = 0x" << e.offset << ";\n";
    }

    size_t max_bw = 0;
    for (const auto& r : records)
    {
        if (!scgen::is_ascii_or_asciz(r.mnemonic))
        {
            max_bw = std::max(max_bw, fmt_bytes(r.bytes).size());
        }
    }

    const size_t label_col = numspaces + 4 + max_bw + 1;
    out << "\n"
        << indent << "static const unsigned char shellcode[] = {\n";

    std::string prev_label;
    size_t num_bytes = 0;
    for (const auto& r : records)
    {
        if (r.label != prev_label)
        {
            out << std::string(label_col, ' ') << "// " << r.label << ":\n";
            prev_label = r.label;
        }
        num_bytes += r.bytes.size();
        const std::string bs = fmt_bytes(r.bytes);
        if (scgen::is_ascii_or_asciz(r.mnemonic))
        {
            out << indent << "    " << bs << " // " << r.mnemonic << "\n";
        }
        else
        {
            out << indent << "    " << std::left << std::setw(static_cast<int>(max_bw)) << bs
                << " // " << r.mnemonic << "\n";
        }
    }
    out << indent << "};\n";
    out << "// clang-format on\n";
    out.flush();

    if (!out)
    {
        std::cerr << "ERROR: failed writing " << file << "\n";
        return EXIT_FAILURE;
    }
    if (num_bytes != full_size)
    {
        std::cerr << "ERROR: encoded bytes (" << std::dec << full_size
                  << ") != output bytes (" << num_bytes << ")\n";
        return EXIT_FAILURE;
    }

    std::cout << "Byte counts match: " << std::dec << num_bytes << " bytes\n";
    std::cout << "Written to " << file << "\n";
    return 0;
}

// argv[1]: output directory for the generated headers (one per build variant).
int main(int argc, char** argv)
{
    const std::string out_dir = argc > 1 ? argv[1] : "generated/debug";
    {
        std::string prelude, body;
        if (build_usercode(prelude, body) || build_code(prelude, body, (out_dir + "/usermode_prx_load.h").c_str()))
        {
            return -__LINE__;
        }
    }
    {
        std::string prelude, body;
        if (build_shellcore(prelude, body) || build_code(prelude, body, (out_dir + "/shellcore_onNewProcess.h").c_str()))
        {
            return -__LINE__;
        }
    }
    {
        std::string prelude, body;
        if (build_videoout(prelude, body) || build_code(prelude, body, (out_dir + "/videoout_120hz.h").c_str()))
        {
            return -__LINE__;
        }
    }
    return 0;
}
