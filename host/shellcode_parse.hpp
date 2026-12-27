#pragma once

// Pure text/assembly parsing helpers for host/shellcode_gen.cpp.
// They include no Keystone/Zydis headers, so that the PC unit tests can call them directly.

#include <cstdint>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace scgen
{

inline std::vector<std::string> split_lines(const std::string& s)
{
    std::vector<std::string> lines;
    std::istringstream ss(s);
    std::string line;
    while (std::getline(ss, line))
    {
        const size_t start = line.find_first_not_of(" \t");
        if (start != std::string::npos)
        {
            lines.push_back(line.substr(start));
        }
        else if (!line.empty())
        {
            lines.push_back(line);
        }
    }
    return lines;
}

inline bool is_label(const std::string& line)
{
    return !line.empty() && line.back() == ':';
}

inline std::string label_name(const std::string& line)
{
    return line.substr(0, line.size() - 1);
}

inline bool is_directive(const std::string& line, const char* name)
{
    const std::string prefix(name);
    if (line.size() < prefix.size() || line.compare(0, prefix.size(), prefix) != 0)
    {
        return false;
    }
    if (line.size() == prefix.size())
    {
        return true;
    }
    const char next = line[prefix.size()];
    return next == ' ' || next == '\t';
}

inline bool is_ascii_or_asciz(const std::string& line, bool* is_asciz_out = nullptr)
{
    if (is_directive(line, ".asciz"))
    {
        if (is_asciz_out)
        {
            *is_asciz_out = true;
        }
        return true;
    }
    if (is_directive(line, ".ascii"))
    {
        if (is_asciz_out)
        {
            *is_asciz_out = false;
        }
        return true;
    }
    return false;
}

inline std::string replace_in_line_quotes(const std::string& line, const std::string& from, const std::string& to, const bool match_inside_quotes)
{
    if (from.empty() || (!line.empty() && line[0] == '#'))
    {
        return line;
    }
    std::string out;
    out.reserve(line.size());
    bool in_quotes = false;
    bool escaped = false;
    size_t i = 0;
    while (i < line.size())
    {
        if (in_quotes == match_inside_quotes && !escaped &&
            i + from.size() <= line.size() && line.compare(i, from.size(), from) == 0)
        {
            out += to;
            i += from.size();
            continue;
        }
        const char c = line[i++];
        out.push_back(c);
        if (escaped)
        {
            escaped = false;
        }
        else if (in_quotes && c == '\\')
        {
            escaped = true;
        }
        else if (c == '"')
        {
            in_quotes = !in_quotes;
        }
    }
    return out;
}

inline std::string replace_outside_quotes(const std::string& line, const std::string& from, const std::string& to)
{
    return replace_in_line_quotes(line, from, to, false);
}

inline std::string replace_inside_quotes(const std::string& line, const std::string& from, const std::string& to)
{
    return replace_in_line_quotes(line, from, to, true);
}

inline std::string strip_comment_outside_quotes(const std::string& line)
{
    bool in_quotes = false;
    bool escaped = false;
    for (size_t i = 0; i < line.size(); ++i)
    {
        const char c = line[i];
        if (escaped)
        {
            escaped = false;
            continue;
        }
        if (in_quotes && c == '\\')
        {
            escaped = true;
            continue;
        }
        if (c == '"')
        {
            in_quotes = !in_quotes;
            continue;
        }
        if (c == '#' && !in_quotes)
        {
            return line.substr(0, i);
        }
    }
    return line;
}

inline std::string trim_right(std::string s)
{
    const size_t end = s.find_last_not_of(" \t\r");
    if (end == std::string::npos)
    {
        return {};
    }
    s.resize(end + 1);
    return s;
}

inline std::string sanitize_asm_line(std::string line)
{
    line = trim_right(strip_comment_outside_quotes(line));
    if (line.empty())
    {
        return line;
    }
    line = replace_outside_quotes(line, "::", "_");
    line = replace_outside_quotes(line, ".L", "L_");
    line = replace_outside_quotes(line, ".addrsig", "#.addrsig");
    line = replace_outside_quotes(line, "@PLT", "");
    line = replace_inside_quotes(line, "\\000", "\\0");
    return line;
}

inline bool is_octal_digit(char c)
{
    return c >= '0' && c <= '7';
}

inline unsigned int hex_digit_to_int(char c)
{
    unsigned int x = static_cast<unsigned char>(c);
    if (x > '9')
    {
        x += 9;
    }
    return x & 0xf;
}

inline bool is_hex_digit(char c)
{
    return (c >= '0' && c <= '9') ||
           (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}

inline size_t encode_utf8(char* dst, char32_t rune)
{
    if (rune <= 0x7F)
    {
        dst[0] = static_cast<char>(rune);
        return 1;
    }
    if (rune <= 0x7FF)
    {
        dst[0] = static_cast<char>(0xC0 | (rune >> 6));
        dst[1] = static_cast<char>(0x80 | (rune & 0x3F));
        return 2;
    }
    if (rune <= 0xFFFF)
    {
        dst[0] = static_cast<char>(0xE0 | (rune >> 12));
        dst[1] = static_cast<char>(0x80 | ((rune >> 6) & 0x3F));
        dst[2] = static_cast<char>(0x80 | (rune & 0x3F));
        return 3;
    }
    dst[0] = static_cast<char>(0xF0 | (rune >> 18));
    dst[1] = static_cast<char>(0x80 | ((rune >> 12) & 0x3F));
    dst[2] = static_cast<char>(0x80 | ((rune >> 6) & 0x3F));
    dst[3] = static_cast<char>(0x80 | (rune & 0x3F));
    return 4;
}

// https://github.com/abseil/abseil-cpp/blob/892f5132899db75d75d909285e70128ca6bd14d3/absl/strings/escaping.cc#L93
inline std::vector<uint8_t> cunescape_content(const std::string& src, std::string& error)
{
    std::vector<uint8_t> out;
    out.reserve(src.size() + 1);

    for (size_t p = 0; p < src.size();)
    {
        if (src[p] != '\\')
        {
            out.push_back(static_cast<uint8_t>(src[p++]));
            continue;
        }

        if (++p >= src.size())
        {
            error = "String cannot end with \\";
            return {};
        }

        switch (src[p])
        {
            case 'a':
                out.push_back('\a');
                break;
            case 'b':
                out.push_back('\b');
                break;
            case 'f':
                out.push_back('\f');
                break;
            case 'n':
                out.push_back('\n');
                break;
            case 'r':
                out.push_back('\r');
                break;
            case 't':
                out.push_back('\t');
                break;
            case 'v':
                out.push_back('\v');
                break;
            case '\\':
                out.push_back('\\');
                break;
            case '?':
                out.push_back('\?');
                break;
            case '\'':
                out.push_back('\'');
                break;
            case '"':
                out.push_back('"');
                break;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            {
                unsigned int ch = static_cast<unsigned int>(src[p] - '0');
                if (p + 1 < src.size() && is_octal_digit(src[p + 1]))
                {
                    ch = ch * 8 + static_cast<unsigned int>(src[++p] - '0');
                }
                if (p + 1 < src.size() && is_octal_digit(src[p + 1]))
                {
                    ch = ch * 8 + static_cast<unsigned int>(src[++p] - '0');
                }
                if (ch > 0xFF)
                {
                    error = "Octal escape value exceeds 0xFF";
                    return {};
                }
                out.push_back(static_cast<uint8_t>(ch));
                break;
            }
            case 'x':
            case 'X':
            {
                if (p + 1 >= src.size() || !is_hex_digit(src[p + 1]))
                {
                    error = "\\x must be followed by at least one hex digit";
                    return {};
                }
                unsigned int ch = 0;
                while (p + 1 < src.size() && is_hex_digit(src[p + 1]))
                {
                    ch = (ch << 4) + hex_digit_to_int(src[++p]);
                    if (ch > 0xFF)
                    {
                        error = "\\x value exceeds 0xFF";
                        return {};
                    }
                }
                out.push_back(static_cast<uint8_t>(ch));
                break;
            }
            case 'u':
            {
                if (p + 4 >= src.size())
                {
                    error = "\\u must be followed by exactly 4 hex digits";
                    return {};
                }
                char32_t rune = 0;
                for (int i = 0; i < 4; ++i)
                {
                    if (!is_hex_digit(src[p + 1]))
                    {
                        error = "\\u must be followed by exactly 4 hex digits";
                        return {};
                    }
                    rune = (rune << 4) + hex_digit_to_int(src[++p]);
                }
                if (rune >= 0xD800 && rune <= 0xDFFF)
                {
                    error = "\\u surrogate character (0xD800-0xDFFF) is invalid";
                    return {};
                }
                char buf[4];
                const size_t n = encode_utf8(buf, rune);
                for (size_t i = 0; i < n; ++i)
                {
                    out.push_back(static_cast<uint8_t>(buf[i]));
                }
                break;
            }
            case 'U':
            {
                if (p + 8 >= src.size())
                {
                    error = "\\U must be followed by exactly 8 hex digits";
                    return {};
                }
                char32_t rune = 0;
                for (int i = 0; i < 8; ++i)
                {
                    if (!is_hex_digit(src[p + 1]))
                    {
                        error = "\\U must be followed by exactly 8 hex digits";
                        return {};
                    }
                    const uint32_t next = (rune << 4) + hex_digit_to_int(src[++p]);
                    if (next > 0x10FFFF)
                    {
                        error = "\\U value exceeds Unicode limit (0x10FFFF)";
                        return {};
                    }
                    rune = next;
                }
                if (rune >= 0xD800 && rune <= 0xDFFF)
                {
                    error = "\\U surrogate character is invalid";
                    return {};
                }
                char buf[4];
                const size_t n = encode_utf8(buf, rune);
                for (size_t i = 0; i < n; ++i)
                {
                    out.push_back(static_cast<uint8_t>(buf[i]));
                }
                break;
            }
            default:
            {
                error = std::string("Unknown escape sequence: \\") + src[p];
                return {};
            }
        }
        ++p;
    }

    out.push_back(0);
    return out;
}

inline bool parse_u64_strict(const std::string& tok, uint64_t& out)
{
    if (tok.empty())
    {
        return false;
    }
    try
    {
        size_t pos = 0;
        const uint64_t val = std::stoull(tok, &pos, 0);
        if (pos != tok.size())
        {
            return false;
        }
        out = val;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

inline bool parse_int_list(const std::string& line, std::vector<uint64_t>& vals)
{
    vals.clear();
    const size_t p = line.find_first_of(" \t");
    if (p == std::string::npos)
    {
        return false;
    }
    std::istringstream ss(line.substr(p));
    std::string tok;
    while (std::getline(ss, tok, ','))
    {
        const size_t s = tok.find_first_not_of(" \t");
        const size_t e = tok.find_last_not_of(" \t");
        if (s == std::string::npos)
        {
            return false;
        }
        uint64_t val = 0;
        if (!parse_u64_strict(tok.substr(s, e - s + 1), val))
        {
            return false;
        }
        vals.push_back(val);
    }
    return !vals.empty();
}

inline bool parse_count_arg(const std::string& line, size_t& out)
{
    const size_t p = line.find_first_of(" \t");
    if (p == std::string::npos)
    {
        return false;
    }
    const size_t s = line.find_first_not_of(" \t", p);
    if (s == std::string::npos)
    {
        return false;
    }
    const size_t comma = line.find(',', s);
    std::string tok = (comma == std::string::npos) ? line.substr(s) : line.substr(s, comma - s);
    const size_t e = tok.find_last_not_of(" \t");
    if (e != std::string::npos)
    {
        tok.resize(e + 1);
    }
    uint64_t val = 0;
    if (!parse_u64_strict(tok, val))
    {
        return false;
    }
    out = static_cast<size_t>(val);
    return true;
}

inline uint8_t parse_skip_fill(const std::string& line)
{
    const size_t comma = line.find(',');
    if (comma == std::string::npos)
    {
        return 0x00;
    }
    const size_t s = line.find_first_not_of(" \t", comma + 1);
    if (s == std::string::npos)
    {
        return 0x00;
    }
    std::string tok = line.substr(s);
    const size_t e = tok.find_last_not_of(" \t");
    if (e != std::string::npos)
    {
        tok.resize(e + 1);
    }
    uint64_t val = 0;
    return parse_u64_strict(tok, val) ? static_cast<uint8_t>(val) : 0x00;
}

/**
 * Returns the labels in the handwritten prelude whose first instruction is
 * "movabs rax, -1". Patchable symbols are only looked for in this set, so that
 * an ordinary -1ULL constant inside compiled C++ code is not exported as a stub
 * offset.
 **/
inline std::unordered_set<std::string> collect_prelude_stubs(const std::string& prelude)
{
    std::unordered_set<std::string> stubs;
    std::string pending_label;
    for (const std::string& raw : split_lines(prelude))
    {
        if (raw.empty() || raw[0] == '#')
        {
            continue;
        }
        const std::string line = sanitize_asm_line(raw);
        if (is_label(line))
        {
            pending_label = label_name(line);
            continue;
        }
        if (!pending_label.empty())
        {
            if (line.rfind("movabs rax, -1", 0) == 0 && pending_label.rfind("__export_", 0) != 0)
            {
                stubs.insert(pending_label);
            }
            pending_label.clear();
        }
    }
    return stubs;
}

}  // namespace scgen
