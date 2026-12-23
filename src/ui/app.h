// WSL GUI Manager - Win32 UI application state and shared interface
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

#include "../core/app_settings.h"
#include "../core/config_ini.h"
#include "../core/i18n.h"
#include "../core/process_runner.h"
#include "../core/template_store.h"
#include "../core/text_codec.h"
#include "../core/tray_model.h"
#include "../core/ui_layout.h"
#include "../core/wsl_commands.h"
#include "../core/wsl_parser.h"
#include "ui_util.h"
#include "resource.h"

#define WSLGM_VERSION L"1.1.0"
#define WSLGM_VERSION_A "1.1.0"

enum PageId {
    PAGE_DASHBOARD = 0,
    PAGE_INSTALL = 1,
    PAGE_TRANSFER = 2,
    PAGE_TEMPLATES = 3,
    PAGE_MOUNT = 4,
    PAGE_CONFIG = 5,
    PAGE_SYSTEM = 6,
    PAGE_SETTINGS = 7,
    PAGE_COUNT = 8,
};

constexpr const wchar_t* kWindowClass = L"WSLGuiManagerMainWindow";
constexpr const wchar_t* kMutexName = L"Local\\WSLGuiManager.SingleInstance";

struct App {
    HINSTANCE inst = nullptr;
    HWND hwnd = nullptr;

    HICON iconAppLarge = nullptr;
    HICON iconAppSmall = nullptr;
    HICON iconTrayRunning = nullptr;
    HICON iconTrayStopped = nullptr;

    HFONT font = nullptr;
    HFONT fontBold = nullptr;
    HFONT fontTitle = nullptr;
    HFONT fontMono = nullptr;
    int dpi = 96;

    UINT taskbarCreatedMsg = 0;

    i18n::Lang lang = i18n::Lang::Ja;
    app::AppSettings settings;
    std::wstring settingsPath;
    std::wstring exePath;
    std::wstring exeDir;
    std::wstring wslExe;
    std::wstring userHome;
    std::wstring appDataDir;
    std::wstring tempDir;

    // Data caches
    std::vector<wsl::Distro> distros;
    std::vector<wsl::OnlineDistro> online;
    std::vector<templates::TemplateInfo> templatesList;
    bool distrosLoading = false;
    bool distrosQueued = false;
    bool onlineLoading = false;
    bool onlineQueued = false;
    int defaultWslVersion = 0; // from HKCU\...\Lxss\DefaultVersion, 0 when unknown

    // Fluent frame
    HWND hosts[PAGE_COUNT]{};
    std::vector<HWND> headerControls[PAGE_COUNT];
    std::vector<HWND> pageControls[PAGE_COUNT];
    int currentPage = PAGE_DASHBOARD;
    RECT contentRect{};
    RECT headerRect{};
    RECT bodyRect{};
    RECT dockRect{};
    RECT sidebarRect{};
    RECT pillRect{};
    RECT previewLabelRect{};
    RECT logLabelRect{};
    int headerButtonsWidth = 0;
    int hoverNav = -1;
    bool hoverTheme = false;
    bool sidebarMouseTracked = false;

    // Old frame fields kept as null for source compatibility
    HWND sidebarTitle = nullptr;
    HWND sidebarSubtitle = nullptr;
    HWND tabButtons[PAGE_COUNT]{};
    HWND previewLabel = nullptr;
    HWND previewEdit = nullptr;
    HWND copyBtn = nullptr;
    HWND logLabel = nullptr;
    HWND logEdit = nullptr;
    HWND statusLabel = nullptr;
    HWND clearBtn = nullptr;
    HWND collapseBtn = nullptr;
    std::string statusText;
    std::string previewCommand;
    std::string logBuffer;

    // Runtime execution state
    int runningTasks = 0;
    bool haveLastExit = false;
    bool lastTaskOk = true;
    int lastExitCode = 0;
    UINT_PTR progressTimer = 0;
    bool dockExpanded = false;
    bool dockUserToggled = false;

    // Tray state
    NOTIFYICONDATAW nid{};
    bool trayAdded = false;
    bool exiting = false;
    bool balloonShown = false;
    bool startedInTray = false;
    bool hiddenToTray = false;
    UINT_PTR trayTimer = 0;
    bool trayMenuOpen = false;

    // Runtime
    HCURSOR arrowCursor = nullptr;
    HBRUSH windowBrush = nullptr;
};

extern App g_app;

struct PageHooks {
    void (*create)(void) = nullptr;
    void (*layout)(const RECT& area) = nullptr;
    void (*relocalize)(void) = nullptr;
    void (*on_distros)(void) = nullptr;
    void (*on_online)(void) = nullptr;
    void (*on_templates)(void) = nullptr;
    void (*on_show)(void) = nullptr;
    bool (*command)(HWND ctrl, int id, int code) = nullptr;
    bool (*notify)(NMHDR* hdr, LRESULT* result) = nullptr;
};

extern PageHooks g_page_hooks[PAGE_COUNT];

// Localization shortcuts
std::string trs(const char* key);
std::string trf(const char* key, std::initializer_list<std::string> args);

// Frame helpers
void set_status(const std::string& text);
void log_append(const std::string& text);
void log_clear();
void set_preview(const std::string& command);
bool is_checked(HWND h);
void set_checked(HWND h, bool v);
void enable_ctrl(HWND h, bool enabled);

// Header action buttons (right side of the page header)
HWND make_header_button(int page, int id, const std::string& text, fl::BtnStyle style = fl::BtnStyle::Secondary);

// Async execution
using DoneCallback = std::function<void(const proc::ProcessResult&)>;
void run_command_async(const std::string& command_line, const std::string& label, DoneCallback on_done, bool log_output = true);
void run_wsl_async(const wsl::Command& cmd, DoneCallback on_done = nullptr, bool log_output = true, bool refresh_after = true);

// Data refresh
void refresh_distros();
void refresh_online();
void refresh_templates_list();
void notify_pages_distros();
void notify_pages_online();
void notify_pages_templates();
void update_tray_icon_and_tip();

// Navigation / window
void switch_page(int page);
void show_main_window(bool activate);
void hide_to_tray();
void relocalize_all();
void apply_fonts_all();
void save_settings_to_disk();
void apply_autostart_registry(bool enable);
void recreate_fonts();
void apply_theme_setting();
void layout_current_page();
void set_dock_expanded(bool expanded);

// CUI launching
std::string build_cui_command_preview(const std::string& distro, const std::string& terminal, const std::string& user,
                                      const std::string& cd, const std::string& shell_type, const std::string& exec_cmd,
                                      bool system_mode);
void launch_cui(const std::string& distro, const std::string& terminal, const std::string& user, const std::string& cd,
                const std::string& shell_type, const std::string& exec_cmd, bool system_mode);

// Cross-page actions
void open_cui_dialog(const std::string& initial_distro);
void install_prefill_from_file(const std::string& file_path);
void transfer_prefill_import(const std::string& distro, const std::string& file_path, bool vhd);
void transfer_prefill_inplace(const std::string& distro, const std::string& file_path);

// Page setup functions
void dashboard_create();
void install_create();
void transfer_create();
void templates_create();
void mount_create();
void config_create();
void system_create();
void settings_create();

// Input validation helper returning translated error or empty string
std::string validate_config_error_text(const std::string& code, const config::KeyDef* def);
