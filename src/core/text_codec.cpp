// WSL GUI Manager - text codec and string utilities
// Copyright (c) 2026 Hikaproj - MIT License
#include "text_codec.h"

#include <algorithm>
#include <cstdio>

namespace text {

static void append_utf8(std::string& out, uint32_t cp)
{
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

std::string utf16le_to_utf8(const std::u16string& s)
{
    std::string out;
    out.reserve(s.size() * 3 / 2 + 4);
    for (size_t i = 0; i < s.size(); ++i) {
        uint32_t u = static_cast<uint32_t>(static_cast<char16_t>(s[i]));
        if (u >= 0xD800 && u <= 0xDBFF) {
            if (i + 1 < s.size()) {
                uint32_t lo = static_cast<uint32_t>(static_cast<char16_t>(s[i + 1]));
                if (lo >= 0xDC00 && lo <= 0xDFFF) {
                    uint32_t cp = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
                    append_utf8(out, cp);
                    ++i;
                    continue;
                }
            }
            append_utf8(out, 0xFFFD);
        } else if (u >= 0xDC00 && u <= 0xDFFF) {
            append_utf8(out, 0xFFFD);
        } else {
            append_utf8(out, u);
        }
    }
    return out;
}

std::u16string utf8_to_utf16le(const std::string& s)
{
    std::u16string out;
    out.reserve(s.size());
    size_t i = 0;
    const size_t n = s.size();
    while (i < n) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        uint32_t cp = 0xFFFD;
        size_t extra = 0;
        if (c < 0x80) {
            cp = c;
        } else if ((c & 0xE0) == 0xC0) {
            cp = c & 0x1F;
            extra = 1;
        } else if ((c & 0xF0) == 0xE0) {
            cp = c & 0x0F;
            extra = 2;
        } else if ((c & 0xF8) == 0xF0) {
            cp = c & 0x07;
            extra = 3;
        } else {
            cp = 0xFFFD;
            extra = 0;
        }
        bool ok = true;
        if (extra > 0) {
            if (i + extra >= n) {
                ok = false;
            } else {
                for (size_t k = 1; k <= extra; ++k) {
                    unsigned char cc = static_cast<unsigned char>(s[i + k]);
                    if ((cc & 0xC0) != 0x80) {
                        ok = false;
                        break;
                    }
                    cp = (cp << 6) | (cc & 0x3F);
                }
            }
        }
        if (!ok) {
            out.push_back(static_cast<char16_t>(0xFFFD));
            ++i;
            continue;
        }
        i += extra + 1;
        if (cp > 0x10FFFF) {
            cp = 0xFFFD;
        }
        if (cp >= 0x10000) {
            cp -= 0x10000;
            out.push_back(static_cast<char16_t>(0xD800 + (cp >> 10)));
            out.push_back(static_cast<char16_t>(0xDC00 + (cp & 0x3FF)));
        } else {
            out.push_back(static_cast<char16_t>(cp));
        }
    }
    return out;
}

std::string strip_nuls(const std::string& s)
{
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c != '\0') {
            out.push_back(c);
        }
    }
    return out;
}

bool looks_like_utf16le(const std::string& bytes)
{
    if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF &&
        static_cast<unsigned char>(bytes[1]) == 0xFE) {
        return true;
    }
    if (bytes.size() < 4 || (bytes.size() % 2) != 0) {
        return false;
    }
    size_t pairs = bytes.size() / 2;
    size_t odd_nuls = 0;
    for (size_t i = 1; i < bytes.size(); i += 2) {
        if (bytes[i] == '\0') {
            ++odd_nuls;
        }
    }
    return odd_nuls * 2 >= pairs; // at least half of the high bytes are NUL
}

std::string decode_console(const std::string& bytes)
{
    if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF &&
        static_cast<unsigned char>(bytes[1]) == 0xFE) {
        std::u16string u16;
        u16.reserve(bytes.size() / 2);
        for (size_t i = 2; i + 1 < bytes.size(); i += 2) {
            uint16_t v = static_cast<uint16_t>(static_cast<unsigned char>(bytes[i])) |
                         (static_cast<uint16_t>(static_cast<unsigned char>(bytes[i + 1])) << 8);
            u16.push_back(static_cast<char16_t>(v));
        }
        return utf16le_to_utf8(u16);
    }
    if (looks_like_utf16le(bytes)) {
        std::u16string u16;
        u16.reserve(bytes.size() / 2);
        for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
            uint16_t v = static_cast<uint16_t>(static_cast<unsigned char>(bytes[i])) |
                         (static_cast<uint16_t>(static_cast<unsigned char>(bytes[i + 1])) << 8);
            u16.push_back(static_cast<char16_t>(v));
        }
        return utf16le_to_utf8(u16);
    }
    std::string s = bytes;
    // UTF-8 BOM
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB && static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
    return strip_nuls(s);
}

std::string trim(const std::string& s)
{
    size_t a = 0;
    size_t b = s.size();
    auto is_ws = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; };
    while (a < b && is_ws(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && is_ws(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string trim_right(const std::string& s)
{
    size_t b = s.size();
    auto is_ws = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; };
    while (b > 0 && is_ws(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(0, b);
}

std::string to_lower_ascii(std::string s)
{
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

std::vector<std::string> split_lines(const std::string& s)
{
    std::vector<std::string> lines;
    std::string cur;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\r') {
            if (i + 1 < s.size() && s[i + 1] == '\n') {
                ++i;
            }
            lines.push_back(cur);
            cur.clear();
        } else if (c == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) {
        lines.push_back(cur);
    }
    return lines;
}

std::string format_bytes(uint64_t bytes)
{
    char buf[64];
    const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB"};
    double v = static_cast<double>(bytes);
    int unit = 0;
    while (v >= 1024.0 && unit < 5) {
        v /= 1024.0;
        ++unit;
    }
    if (unit == 0) {
        std::snprintf(buf, sizeof(buf), "%llu B", static_cast<unsigned long long>(bytes));
    } else if (v >= 100.0) {
        std::snprintf(buf, sizeof(buf), "%.0f %s", v, units[unit]);
    } else if (v >= 10.0) {
        std::snprintf(buf, sizeof(buf), "%.1f %s", v, units[unit]);
    } else {
        std::snprintf(buf, sizeof(buf), "%.2f %s", v, units[unit]);
    }
    return buf;
}

size_t utf8_length(const std::string& s)
{
    size_t n = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            ++n;
        }
    }
    return n;
}

} // namespace text
