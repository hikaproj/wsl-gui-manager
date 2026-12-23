// WSL GUI Manager - application settings persistence
// Copyright (c) 2026 Hikaproj - MIT License
#include "app_settings.h"
#include "text_codec.h"
#include "theme.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace app {

static std::string join_path(const std::string& a, const std::string& b)
{
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + b;
    return a + "/" + b;
}

AppSettings default_settings(const std::string& user_home)
{
    AppSettings s;
    s.language = "ja";
    if (!user_home.empty()) {
        s.template_dir = join_path(user_home, "WSLTemplates");
        s.install_dir = join_path(user_home, "WSL");
    } else {
        s.template_dir = "WSLTemplates";
        s.install_dir = "WSL";
    }
    s.terminal = "wt.exe";
    s.minimize_to_tray = true;
    s.autostart = false;
    s.start_minimized = false;
    s.show_tray_notifications = true;
    s.confirm_destructive = true;
    s.theme = "system";
    return s;
}

static std::string bool_str(bool v)
{
    return v ? "true" : "false";
}

static bool parse_bool(const std::string& v, bool fallback)
{
    std::string l = text::to_lower_ascii(text::trim(v));
    if (l == "true" || l == "1" || l == "yes" || l == "on") return true;
    if (l == "false" || l == "0" || l == "no" || l == "off") return false;
    return fallback;
}

std::string serialize_settings(const AppSettings& s)
{
    std::string out;
    out += "# WSL GUI Manager settings\n";
    out += "language=" + s.language + "\n";
    out += "template_dir=" + s.template_dir + "\n";
    out += "install_dir=" + s.install_dir + "\n";
    out += "terminal=" + s.terminal + "\n";
    out += "minimize_to_tray=" + bool_str(s.minimize_to_tray) + "\n";
    out += "autostart=" + bool_str(s.autostart) + "\n";
    out += "start_minimized=" + bool_str(s.start_minimized) + "\n";
    out += "show_tray_notifications=" + bool_str(s.show_tray_notifications) + "\n";
    out += "confirm_destructive=" + bool_str(s.confirm_destructive) + "\n";
    out += "theme=" + wsltheme::normalize_mode(s.theme) + "\n";
    return out;
}

AppSettings parse_settings(const std::string& input, const AppSettings& defaults)
{
    AppSettings s = defaults;
    std::string content = input;
    if (content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEF &&
        static_cast<unsigned char>(content[1]) == 0xBB && static_cast<unsigned char>(content[2]) == 0xBF) {
        content.erase(0, 3);
    }
    for (const std::string& raw_line : text::split_lines(content)) {
        std::string line = text::trim(raw_line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = text::to_lower_ascii(text::trim(line.substr(0, eq)));
        std::string val = text::trim(line.substr(eq + 1));
        if (key == "language") s.language = val;
        else if (key == "template_dir") s.template_dir = val;
        else if (key == "install_dir") s.install_dir = val;
        else if (key == "terminal") s.terminal = val;
        else if (key == "minimize_to_tray") s.minimize_to_tray = parse_bool(val, s.minimize_to_tray);
        else if (key == "autostart") s.autostart = parse_bool(val, s.autostart);
        else if (key == "start_minimized") s.start_minimized = parse_bool(val, s.start_minimized);
        else if (key == "show_tray_notifications") s.show_tray_notifications = parse_bool(val, s.show_tray_notifications);
        else if (key == "confirm_destructive") s.confirm_destructive = parse_bool(val, s.confirm_destructive);
        else if (key == "theme") s.theme = wsltheme::normalize_mode(val);
    }
    return s;
}

std::string settings_file_path(const std::string& base_dir)
{
    return join_path(base_dir, "app_settings.ini");
}

bool load_settings(const std::string& path, AppSettings* out)
{
    if (!out) return false;
    std::ifstream in(fs::u8path(path), std::ios::binary);
    if (!in) return false;
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    *out = parse_settings(content, *out);
    return true;
}

bool save_settings(const std::string& path, const AppSettings& s)
{
    std::error_code ec;
    fs::path p = fs::u8path(path);
    if (p.has_parent_path()) {
        fs::create_directories(p.parent_path(), ec);
    }
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << serialize_settings(s);
    out.flush();
    return out.good();
}

bool is_supported_terminal(const std::string& id)
{
    return id == "wt.exe" || id == "pwsh.exe" || id == "powershell.exe" || id == "cmd.exe" || id == "console";
}

} // namespace app
