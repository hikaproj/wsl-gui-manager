// WSL GUI Manager - tray menu model, startup argument parsing and helpers
// Copyright (c) 2026 Hikaproj - MIT License
#include "tray_model.h"
#include "text_codec.h"
#include "wsl_commands.h"

#include <algorithm>

namespace tray {

static std::string lower(std::string s)
{
    return text::to_lower_ascii(std::move(s));
}

static TrayItem separator()
{
    TrayItem it;
    it.kind = ItemKind::Separator;
    return it;
}

TrayMenu build_menu(const std::vector<TrayDistro>& input_distros)
{
    TrayMenu menu;
    // Default distribution first, then alphabetical.
    std::vector<TrayDistro> distros = input_distros;
    std::sort(distros.begin(), distros.end(), [](const TrayDistro& a, const TrayDistro& b) {
        if (a.is_default != b.is_default) return a.is_default;
        return lower(a.name) < lower(b.name);
    });
    menu.distro_count = static_cast<int>(distros.size());

    TrayItem open_item;
    open_item.cmd = TrayCommand::OpenWindow;
    open_item.id = kIdOpenWindow;
    open_item.label_key = "tray.open";
    menu.items.push_back(open_item);
    menu.items.push_back(separator());

    if (distros.empty()) {
        TrayItem none_item;
        none_item.kind = ItemKind::Command;
        none_item.cmd = TrayCommand::None;
        none_item.id = kIdNoDistros;
        none_item.label_key = "tray.no_distros";
        none_item.enabled = false;
        menu.items.push_back(none_item);
    } else {
        for (size_t i = 0; i < distros.size(); ++i) {
            const TrayDistro& d = distros[i];
            if (d.running) {
                menu.any_running = true;
                ++menu.running_count;
            }
            int base = kIdDistroBase + static_cast<int>(i) * 10;
            TrayItem sub;
            sub.kind = ItemKind::Submenu;
            sub.id = base + kSlotMenu;
            sub.label_key = d.name;
            sub.literal_label = true;
            sub.distro = d.name;
            sub.running = d.running;
            sub.is_default = d.is_default;

            TrayItem term;
            term.cmd = TrayCommand::DistroTerminal;
            term.id = base + kSlotTerminal;
            term.label_key = "tray.distro.terminal";
            term.distro = d.name;
            term.enabled = true;
            sub.children.push_back(term);

            TrayItem start;
            start.cmd = TrayCommand::DistroStart;
            start.id = base + kSlotStart;
            start.label_key = "tray.distro.start";
            start.distro = d.name;
            start.enabled = !d.running;
            sub.children.push_back(start);

            TrayItem stop;
            stop.cmd = TrayCommand::DistroStop;
            stop.id = base + kSlotStop;
            stop.label_key = "tray.distro.stop";
            stop.distro = d.name;
            stop.enabled = d.running;
            sub.children.push_back(stop);

            TrayItem explore;
            explore.cmd = TrayCommand::DistroExplore;
            explore.id = base + kSlotExplore;
            explore.label_key = "tray.distro.explore";
            explore.distro = d.name;
            explore.enabled = true;
            sub.children.push_back(explore);

            menu.items.push_back(sub);
        }
    }

    menu.items.push_back(separator());

    TrayItem stop_all;
    stop_all.cmd = TrayCommand::StopAll;
    stop_all.id = kIdStopAll;
    stop_all.label_key = "tray.stop_all";
    stop_all.enabled = menu.any_running;
    menu.items.push_back(stop_all);

    menu.items.push_back(separator());

    TrayItem templates_item;
    templates_item.cmd = TrayCommand::OpenTemplates;
    templates_item.id = kIdTemplates;
    templates_item.label_key = "tray.templates";
    menu.items.push_back(templates_item);

    TrayItem settings_item;
    settings_item.cmd = TrayCommand::OpenSettings;
    settings_item.id = kIdSettings;
    settings_item.label_key = "tray.settings";
    menu.items.push_back(settings_item);

    menu.items.push_back(separator());

    {
        TrayItem theme_sub;
        theme_sub.kind = ItemKind::Submenu;
        theme_sub.id = kIdThemeSystem;
        theme_sub.label_key = "tray.theme";
        TrayItem sys;
        sys.cmd = TrayCommand::ThemeSystem;
        sys.id = kIdThemeSystem;
        sys.label_key = "theme.system";
        theme_sub.children.push_back(sys);
        TrayItem light;
        light.cmd = TrayCommand::ThemeLight;
        light.id = kIdThemeLight;
        light.label_key = "theme.light";
        theme_sub.children.push_back(light);
        TrayItem dark;
        dark.cmd = TrayCommand::ThemeDark;
        dark.id = kIdThemeDark;
        dark.label_key = "theme.dark";
        theme_sub.children.push_back(dark);
        menu.items.push_back(theme_sub);
    }

    TrayItem exit_item;
    exit_item.cmd = TrayCommand::Exit;
    exit_item.id = kIdExit;
    exit_item.label_key = "tray.exit";
    menu.items.push_back(exit_item);

    return menu;
}

static const TrayItem* find_item_rec(const std::vector<TrayItem>& items, int id)
{
    for (const TrayItem& it : items) {
        if (it.id == id) return &it;
        const TrayItem* child = find_item_rec(it.children, id);
        if (child) return child;
    }
    return nullptr;
}

const TrayItem* find_item(const TrayMenu& menu, int id)
{
    return find_item_rec(menu.items, id);
}

TrayCommand decode_command_id(int id, std::string* distro, int distro_count)
{
    if (distro) distro->clear();
    if (id == kIdOpenWindow) return TrayCommand::OpenWindow;
    if (id == kIdStopAll) return TrayCommand::StopAll;
    if (id == kIdTemplates) return TrayCommand::OpenTemplates;
    if (id == kIdSettings) return TrayCommand::OpenSettings;
    if (id == kIdThemeSystem) return TrayCommand::ThemeSystem;
    if (id == kIdThemeLight) return TrayCommand::ThemeLight;
    if (id == kIdThemeDark) return TrayCommand::ThemeDark;
    if (id == kIdExit) return TrayCommand::Exit;
    if (id >= kIdDistroBase && id < kIdDistroBase + distro_count * 10) {
        int offset = id - kIdDistroBase;
        int slot = offset % 10;
        if (slot == kSlotTerminal) return TrayCommand::DistroTerminal;
        if (slot == kSlotStart) return TrayCommand::DistroStart;
        if (slot == kSlotStop) return TrayCommand::DistroStop;
        if (slot == kSlotExplore) return TrayCommand::DistroExplore;
    }
    return TrayCommand::None;
}

StartupOptions parse_startup_args(const std::vector<std::string>& argv)
{
    StartupOptions opt;
    for (size_t i = 1; i < argv.size(); ++i) {
        const std::string& a = argv[i];
        if (a == "--tray") {
            opt.tray = true;
        } else if (a == "--minimized") {
            opt.minimized = true;
        } else if (a == "--help" || a == "-h" || a == "/?") {
            opt.show_help = true;
        } else if (a == "--version" || a == "-v") {
            opt.show_version = true;
        } else if (a == "--quit") {
            opt.quit = true;
        } else if (a == "--distro" && i + 1 < argv.size()) {
            opt.distro = argv[++i];
        }
    }
    return opt;
}

std::string startup_usage(const std::string& exe_name)
{
    return "Usage: " + exe_name + " [--tray] [--minimized] [--distro <name>] [--quit] [--version] [--help]\n";
}

std::string autostart_command_line(const std::string& exe_path)
{
    return wsl::quote_arg(exe_path) + " --tray";
}

std::string build_compact_script(const std::string& vhdx_path)
{
    // Escape single quotes for PowerShell single-quoted strings.
    std::string escaped;
    for (char c : vhdx_path) {
        if (c == '\'') {
            escaped += "''";
        } else {
            escaped.push_back(c);
        }
    }
    std::string s;
    s += "# WSL GUI Manager - compact a WSL 2 virtual hard disk\n";
    s += "# Run this script in an elevated PowerShell window (Run as Administrator).\n";
    s += "$ErrorActionPreference = 'Stop'\n";
    s += "$vhd = '" + escaped + "'\n";
    s += "wsl.exe --shutdown\n";
    s += "Start-Sleep -Seconds 3\n";
    s += "if (Get-Command Optimize-VHD -ErrorAction SilentlyContinue) {\n";
    s += "    Optimize-VHD -Path $vhd -Mode Full\n";
    s += "} else {\n";
    s += "    $lines = @('select vdisk file=\"' + $vhd + '\"', 'compact vdisk')\n";
    s += "    $tmp = Join-Path $env:TEMP 'wsl-gui-manager-compact.txt'\n";
    s += "    Set-Content -Path $tmp -Value $lines -Encoding ASCII\n";
    s += "    diskpart /s $tmp\n";
    s += "    Remove-Item -Path $tmp -ErrorAction SilentlyContinue\n";
    s += "}\n";
    return s;
}

std::string build_list_disks_command()
{
    return "powershell.exe -NoProfile -Command \"Get-CimInstance Win32_DiskDrive | Select-Object DeviceID,Model,Size | Format-Table -AutoSize\"";
}

} // namespace tray
