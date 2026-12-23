// WSL GUI Manager - application settings persistence
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>

namespace app {

struct AppSettings {
    std::string language = "ja";           // ja, en, zh-CN, zh-TW, ko, es, fr, de
    std::string template_dir;              // folder scanned for templates
    std::string install_dir;               // default install location for new distros
    std::string terminal = "wt.exe";       // wt.exe, pwsh.exe, powershell.exe, cmd.exe
    bool minimize_to_tray = true;          // keep running in the notification area on close/minimize
    bool autostart = false;                // start with Windows (HKCU Run, --tray)
    bool start_minimized = false;          // start hidden in the tray
    bool show_tray_notifications = true;   // show the minimize balloon once per session
    bool confirm_destructive = true;       // ask before unregister/delete
    std::string theme = "system";          // system, light, dark
};

AppSettings default_settings(const std::string& user_home);
std::string serialize_settings(const AppSettings& s);
AppSettings parse_settings(const std::string& text, const AppSettings& defaults);
std::string settings_file_path(const std::string& base_dir);
bool load_settings(const std::string& path, AppSettings* out);
bool save_settings(const std::string& path, const AppSettings& s);

// Supported terminal identifiers.
bool is_supported_terminal(const std::string& id);

} // namespace app
