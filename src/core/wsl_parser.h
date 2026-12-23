// WSL GUI Manager - parser for wsl.exe console output
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wsl {

struct Distro {
    std::string name;
    std::string state;
    int version = 0;
    bool is_default = false;
    bool running = false;
    std::string base_path;      // filled on Windows from the registry
    std::string disk_path;      // base_path + ext4.vhdx when available
    uint64_t disk_size_bytes = 0;
};

struct OnlineDistro {
    std::string name;
    std::string friendly_name;
};

struct KeyValueList {
    std::vector<std::pair<std::string, std::string>> items;
    std::string raw;

    // Case-insensitive key lookup; returns empty string when absent.
    std::string get(const std::string& key) const;
    bool has(const std::string& key) const;
};

// Input is already decoded UTF-8 text (see text::decode_console).
std::vector<Distro> parse_list_verbose(const std::string& text);
std::vector<OnlineDistro> parse_list_online(const std::string& text);
std::vector<std::string> parse_list_quiet(const std::string& text);
KeyValueList parse_key_values(const std::string& text);

// Recognizes localized running states (Running, 実行中, ...).
bool is_running_state(const std::string& state);

// Returns the name of the default distribution or an empty string.
std::string default_distro_name(const std::vector<Distro>& distros);

// Split a line into columns separated by two or more spaces.
std::vector<std::string> split_columns(const std::string& line);

} // namespace wsl
