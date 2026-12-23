// WSL GUI Manager - parser for wsl.exe console output
// Copyright (c) 2026 Hikaproj - MIT License
#include "wsl_parser.h"
#include "text_codec.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace wsl {

static std::string lower(std::string s)
{
    return text::to_lower_ascii(std::move(s));
}

static bool starts_with_bullet(const std::string& s)
{
    // Bullet characters used by wsl --list output: ASCII '*', full-width '*',
    // middle dot, or U+2022 encoded in UTF-8, may be followed by spaces.
    if (s.empty()) {
        return false;
    }
    if (s[0] == '*') {
        return true;
    }
    if (s.size() >= 3) {
        unsigned char a = static_cast<unsigned char>(s[0]);
        if (a == 0xEF) { // U+FF0A or U+2022 both start with EF
            return true;
        }
    }
    return false;
}

std::vector<std::string> split_columns(const std::string& line)
{
    std::vector<std::string> cols;
    size_t i = 0;
    const size_t n = line.size();
    while (i < n) {
        while (i < n && (line[i] == ' ' || line[i] == '\t')) ++i;
        if (i >= n) break;
        size_t start = i;
        size_t end = i;
        while (i < n) {
            if (line[i] == ' ' || line[i] == '\t') {
                // Count the run of whitespace.
                size_t j = i;
                while (j < n && (line[j] == ' ' || line[j] == '\t')) ++j;
                bool is_sep = (j - i) >= 2 || (line[i] == '\t');
                if (is_sep) {
                    break;
                }
                i = j; // single space stays inside the column
            } else {
                ++i;
            }
        }
        end = i;
        while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\t')) --end;
        cols.push_back(line.substr(start, end - start));
    }
    return cols;
}

bool is_running_state(const std::string& state)
{
    std::string s = lower(text::trim(state));
    if (s.empty()) {
        return false;
    }
    // Exact-ish localized names.
    static const char* running_values[] = {
        "running", "\xe5\xae\x9f\xe8\xa1\x8c\xe4\xb8\xad",           // ja: 実行中
        "\xe6\xad\xa3\xe5\x9c\xa8\xe8\xbf\x90\xe8\xa1\x8c",          // zh-CN: 正在运行
        "\xe5\x9f\xb7\xe8\xa1\x8c\xe4\xb8\xad",                      // zh-TW: 執行中
        "\xec\x8b\xa4\xed\x96\x89 \xec\xa4\x91",                     // ko: 실행 중
        "en ejecuci\xc3\xb3n",                                        // es
        ("en cours d'ex\xc3\xa9" "cution"),                                // fr
        "wird ausgef\xc3\xbchrt",                                     // de
        "em execu\xc3\xa7\xc3\xa3o",                                 // pt
        "in esecuzione",                                              // it
        "bezig",                                                      // nl
    };
    for (const char* v : running_values) {
        if (s == v) {
            return true;
        }
    }
    // Fallback prefixes for locales with slight differences.
    if (s.rfind("running", 0) == 0 || s.find("\xe5\xae\x9f\xe8\xa1\x8c\xe4\xb8\xad") != std::string::npos) {
        return true;
    }
    return false;
}

std::vector<Distro> parse_list_verbose(const std::string& input)
{
    std::vector<Distro> out;
    std::string text = text::decode_console(input);
    std::vector<std::string> lines = text::split_lines(text);
    bool header_seen = false;
    for (const std::string& raw_line : lines) {
        std::string line = text::trim_right(raw_line);
        if (line.empty()) {
            continue;
        }
        if (!header_seen) {
            // Skip the header line ("NAME STATE VERSION" or localized).
            if (line.find("NAME") != std::string::npos || line.find("VERSION") != std::string::npos ||
                line.find("\xe5\x90\x8d\xe5\x89\x8d") != std::string::npos) {
                header_seen = true;
                continue;
            }
        }
        Distro d;
        std::string work = line;
        // Leading spaces are allowed before the default marker.
        size_t pos = work.find_first_not_of(" \t");
        if (pos != std::string::npos) {
            work = work.substr(pos);
        }
        if (starts_with_bullet(work)) {
            d.is_default = true;
            // Strip bullet piece (1 or 3 bytes) then spaces.
            size_t skip = 1;
            if (work.size() >= 3 && static_cast<unsigned char>(work[0]) == 0xEF) {
                skip = 3;
            }
            work = work.substr(skip);
            size_t p2 = work.find_first_not_of(" \t");
            work = (p2 == std::string::npos) ? std::string() : work.substr(p2);
        }
        if (work.empty()) {
            continue;
        }
        std::vector<std::string> cols = split_columns(work);
        if (cols.empty()) {
            continue;
        }
        d.name = cols[0];
        if (d.name.empty() || d.name == "*") {
            continue;
        }
        if (cols.size() >= 2) {
            d.state = cols[1];
        }
        if (cols.size() >= 3) {
            std::string ver = text::trim(cols.back());
            if (!ver.empty() && std::all_of(ver.begin(), ver.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) {
                d.version = std::atoi(ver.c_str());
            } else {
                // Try the second column as version if ordering differs.
                for (size_t i = 1; i < cols.size(); ++i) {
                    if (cols[i] == "1" || cols[i] == "2") {
                        d.version = std::atoi(cols[i].c_str());
                    }
                }
            }
        }
        d.running = is_running_state(d.state);
        out.push_back(d);
    }
    return out;
}

std::vector<OnlineDistro> parse_list_online(const std::string& input)
{
    std::vector<OnlineDistro> out;
    std::string text = text::decode_console(input);
    for (const std::string& raw_line : text::split_lines(text)) {
        std::string line = text::trim_right(raw_line);
        if (line.empty()) {
            continue;
        }
        std::vector<std::string> cols = split_columns(line);
        if (cols.empty()) {
            continue;
        }
        std::string first = lower(cols[0]);
        if (first == "name" || cols[0].find("\xe5\x90\x8d\xe5\x89\x8d") != std::string::npos) {
            continue; // header
        }
        OnlineDistro o;
        o.name = cols[0];
        if (cols.size() >= 2) {
            o.friendly_name = cols[1];
        }
        if (o.name.empty()) {
            continue;
        }
        out.push_back(o);
    }
    return out;
}

std::vector<std::string> parse_list_quiet(const std::string& input)
{
    std::vector<std::string> out;
    std::string text = text::decode_console(input);
    for (const std::string& raw_line : text::split_lines(text)) {
        std::string line = text::trim(raw_line);
        if (!line.empty()) {
            out.push_back(line);
        }
    }
    return out;
}

std::string KeyValueList::get(const std::string& key) const
{
    std::string k = lower(text::trim(key));
    for (const auto& item : items) {
        if (lower(text::trim(item.first)) == k) {
            return item.second;
        }
    }
    return std::string();
}

bool KeyValueList::has(const std::string& key) const
{
    std::string k = lower(text::trim(key));
    for (const auto& item : items) {
        if (lower(text::trim(item.first)) == k) {
            return true;
        }
    }
    return false;
}

KeyValueList parse_key_values(const std::string& input)
{
    KeyValueList kv;
    kv.raw = text::decode_console(input);
    for (const std::string& raw_line : text::split_lines(kv.raw)) {
        std::string line = text::trim(raw_line);
        if (line.empty()) {
            continue;
        }
        size_t colon = line.find(':');
        if (colon == std::string::npos) {
            continue;
        }
        std::string key = text::trim(line.substr(0, colon));
        std::string val = text::trim(line.substr(colon + 1));
        if (key.empty()) {
            continue;
        }
        kv.items.emplace_back(key, val);
    }
    return kv;
}

std::string default_distro_name(const std::vector<Distro>& distros)
{
    for (const Distro& d : distros) {
        if (d.is_default) {
            return d.name;
        }
    }
    return std::string();
}

} // namespace wsl
