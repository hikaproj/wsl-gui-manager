// WSL GUI Manager - tray menu model, startup argument parsing and helpers
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>
#include <vector>

namespace tray {

enum class ItemKind { Command, Separator, Submenu };

enum class TrayCommand {
    None,
    OpenWindow,
    DistroTerminal,
    DistroStart,
    DistroStop,
    DistroExplore,
    StopAll,
    OpenTemplates,
    OpenSettings,
    ThemeSystem,
    ThemeLight,
    ThemeDark,
    Exit,
};

struct TrayItem {
    ItemKind kind = ItemKind::Command;
    TrayCommand cmd = TrayCommand::None;
    int id = 0;
    std::string label_key;   // i18n key, or literal distro name when literal_label is set
    std::string distro;
    bool literal_label = false;
    bool enabled = true;
    bool running = false;
    bool is_default = false;
    std::vector<TrayItem> children;
};

struct TrayDistro {
    std::string name;
    bool running = false;
    bool is_default = false;
};

struct TrayMenu {
    std::vector<TrayItem> items;
    bool any_running = false;
    int running_count = 0;
    int distro_count = 0;
};

// Fixed command ids shared between the model and the Win32 message handler.
constexpr int kIdOpenWindow = 40001;
constexpr int kIdStopAll = 40200;
constexpr int kIdTemplates = 40201;
constexpr int kIdSettings = 40202;
constexpr int kIdExit = 40203;
constexpr int kIdNoDistros = 40204;
constexpr int kIdThemeSystem = 40205;
constexpr int kIdThemeLight = 40206;
constexpr int kIdThemeDark = 40207;
constexpr int kIdDistroBase = 41000;
constexpr int kIdWindowRestoreMessage = 0x8003; // WM_APP + 3
constexpr int kTrayCallbackMessage = 0x8001;   // WM_APP + 1
constexpr int kRunDoneMessage = 0x8002;        // WM_APP + 2
constexpr int kQuitMessage = 0x8005;           // WM_APP + 5: graceful exit requested by --quit

// Distro submenu ids: base + index * 10 + slot
constexpr int kSlotMenu = 0;
constexpr int kSlotTerminal = 1;
constexpr int kSlotStart = 2;
constexpr int kSlotStop = 3;
constexpr int kSlotExplore = 4;

TrayMenu build_menu(const std::vector<TrayDistro>& distros);
const TrayItem* find_item(const TrayMenu& menu, int id);
TrayCommand decode_command_id(int id, std::string* distro, int distro_count);

struct StartupOptions {
    bool tray = false;       // --tray: start in the notification area
    bool minimized = false;  // --minimized: start minimized
    bool show_help = false;  // --help
    bool show_version = false; // --version
    bool quit = false;       // --quit: ask a running instance to exit gracefully
    std::string distro;      // --distro <name>
};

StartupOptions parse_startup_args(const std::vector<std::string>& argv);
std::string startup_usage(const std::string& exe_name);

// Registry Run value name and command line for autostart.
constexpr const char* kAutostartValueName = "WSLGuiManager";
std::string autostart_command_line(const std::string& exe_path);

// Generates a PowerShell script (run as administrator) that shuts WSL down and
// compacts the given ext4.vhdx using Optimize-VHD or the diskpart fallback.
std::string build_compact_script(const std::string& vhdx_path);

// Generates a PowerShell one-liner used for listing physical disks.
std::string build_list_disks_command();

} // namespace tray
