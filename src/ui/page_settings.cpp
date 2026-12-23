// WSL GUI Manager - Application settings page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

namespace {

enum {
    ID_SET_LANG = 1701,
    ID_SET_TEMPLATE_DIR = 1702,
    ID_SET_TEMPLATE_BROWSE = 1703,
    ID_SET_TEMPLATE_OPEN = 1704,
    ID_SET_INSTALL_DIR = 1705,
    ID_SET_INSTALL_BROWSE = 1706,
    ID_SET_TERMINAL = 1707,
    ID_SET_MINIMIZE = 1708,
    ID_SET_AUTOSTART = 1709,
    ID_SET_START_MIN = 1710,
    ID_SET_NOTIFICATIONS = 1711,
    ID_SET_CONFIRM = 1712,
    ID_SET_SAVE = 1713,
    ID_SET_OPEN_FOLDER = 1714,
    ID_SET_LANG_HINT = 1715,
    ID_SET_AUTOSTART_NOTE = 1716,
    ID_SET_TRAY_TITLE = 1717,
    ID_SET_ABOUT = 1718,
    ID_SET_LBL_BASE = 1720, // 1720 language, 1721 template, 1722 install, 1723 terminal
};

HWND s_lang = nullptr;
HWND s_template_dir = nullptr;
HWND s_template_browse = nullptr;
HWND s_template_open = nullptr;
HWND s_install_dir = nullptr;
HWND s_install_browse = nullptr;
HWND s_terminal = nullptr;
HWND s_minimize = nullptr;
HWND s_autostart = nullptr;
HWND s_start_min = nullptr;
HWND s_notifications = nullptr;
HWND s_confirm = nullptr;
HWND s_save = nullptr;
HWND s_open_folder = nullptr;
HWND s_lang_hint = nullptr;
HWND s_autostart_note = nullptr;
HWND s_tray_title = nullptr;
HWND s_about = nullptr;
HWND s_labels[4]{};

int terminal_index_from_id(const std::string& id)
{
    if (id == "wt.exe") return 0;
    if (id == "pwsh.exe") return 1;
    if (id == "powershell.exe") return 2;
    if (id == "cmd.exe") return 3;
    return 4; // console
}

std::string terminal_id_from_index(int idx)
{
    switch (idx) {
    case 0: return "wt.exe";
    case 1: return "pwsh.exe";
    case 2: return "powershell.exe";
    case 3: return "cmd.exe";
    default: return "console";
    }
}

void populate_from_settings()
{
    int lang_idx = 0;
    for (size_t i = 0; i < i18n::languages().size(); ++i) {
        if (i18n::languages()[i].lang == g_app.lang) lang_idx = static_cast<int>(i);
    }
    combo_set_index(s_lang, lang_idx);
    set_text(s_template_dir, g_app.settings.template_dir);
    set_text(s_install_dir, g_app.settings.install_dir);
    combo_set_index(s_terminal, terminal_index_from_id(g_app.settings.terminal));
    set_checked(s_minimize, g_app.settings.minimize_to_tray);
    set_checked(s_autostart, g_app.settings.autostart);
    set_checked(s_start_min, g_app.settings.start_minimized);
    set_checked(s_notifications, g_app.settings.show_tray_notifications);
    set_checked(s_confirm, g_app.settings.confirm_destructive);
}

void relocalize()
{
    const char* label_keys[4] = {"settings.language", "settings.template_dir", "settings.install_dir",
                                 "settings.terminal"};
    for (int i = 0; i < 4; ++i) set_text(s_labels[i], trs(label_keys[i]));
    set_text(s_lang_hint, trs("settings.language_hint"));
    set_text(s_template_browse, trs("btn.browse"));
    set_text(s_template_open, trs("btn.open_folder"));
    set_text(s_install_browse, trs("btn.browse"));
    set_text(s_minimize, trs("settings.minimize_to_tray"));
    set_text(s_autostart, trs("settings.autostart"));
    set_text(s_start_min, trs("settings.start_minimized"));
    set_text(s_notifications, trs("settings.show_notifications"));
    set_text(s_confirm, trs("settings.confirm_destructive"));
    set_text(s_tray_title, trs("settings.tray_group"));
    set_text(s_autostart_note, trs("settings.autostart_note"));
    set_text(s_save, trs("settings.save_btn"));
    set_text(s_open_folder, trs("settings.open_file_btn"));
    set_text(s_about, trs("settings.about"));

    int cur_lang = combo_selected(s_lang);
    combo_reset(s_lang);
    for (const i18n::LangInfo& li : i18n::languages()) {
        combo_add(s_lang, li.native_name);
    }
    combo_set_index(s_lang, cur_lang < 0 ? 0 : cur_lang);

    int cur_term = combo_selected(s_terminal);
    combo_reset(s_terminal);
    combo_add(s_terminal, trs("cui.terminal.wt"));
    combo_add(s_terminal, trs("cui.terminal.pwsh"));
    combo_add(s_terminal, trs("cui.terminal.powershell"));
    combo_add(s_terminal, trs("cui.terminal.cmd"));
    combo_add(s_terminal, trs("settings.terminal.console"));
    combo_set_index(s_terminal, cur_term < 0 ? 0 : cur_term);
}

void layout(const RECT& area)
{
    int x = area.left;
    int y = area.top;
    int w = area.right - area.left;
    int row = S(30);
    int label_w = S(180);
    int cx = x + label_w + S(6);

    MoveWindow(s_labels[0], x, y + S(4), label_w, S(20), TRUE);
    MoveWindow(s_lang, cx, y, S(220), S(200), TRUE);
    MoveWindow(s_lang_hint, cx + S(230), y + S(4), w - label_w - S(236), S(20), TRUE);
    y += row;

    MoveWindow(s_labels[1], x, y + S(4), label_w, S(20), TRUE);
    MoveWindow(s_template_dir, cx, y, w - label_w - S(6) - S(160), S(24), TRUE);
    MoveWindow(s_template_browse, area.right - S(154), y, S(72), S(24), TRUE);
    MoveWindow(s_template_open, area.right - S(76), y, S(76), S(24), TRUE);
    y += row;

    MoveWindow(s_labels[2], x, y + S(4), label_w, S(20), TRUE);
    MoveWindow(s_install_dir, cx, y, w - label_w - S(6) - S(78), S(24), TRUE);
    MoveWindow(s_install_browse, area.right - S(72), y, S(72), S(24), TRUE);
    y += row;

    MoveWindow(s_labels[3], x, y + S(4), label_w, S(20), TRUE);
    MoveWindow(s_terminal, cx, y, S(280), S(200), TRUE);
    y += S(36);

    MoveWindow(s_tray_title, x, y, w, S(20), TRUE);
    SendMessageW(s_tray_title, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.fontBold), TRUE);
    y += S(24);
    int ch = S(24);
    MoveWindow(s_minimize, x, y, w, ch, TRUE);
    y += ch;
    MoveWindow(s_autostart, x, y, w, ch, TRUE);
    y += ch;
    MoveWindow(s_autostart_note, x + S(22), y, w - S(22), S(20), TRUE);
    y += S(22);
    MoveWindow(s_start_min, x, y, w, ch, TRUE);
    y += ch;
    MoveWindow(s_notifications, x, y, w, ch, TRUE);
    y += ch;
    MoveWindow(s_confirm, x, y, w, ch, TRUE);
    y += ch + S(6);

    MoveWindow(s_save, x, y, S(150), S(30), TRUE);
    MoveWindow(s_open_folder, x + S(160), y, S(200), S(30), TRUE);
    MoveWindow(s_about, x + S(372), y + S(6), w - S(372), S(20), TRUE);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_SET_LANG && code == CBN_SELCHANGE) {
        int idx = combo_selected(s_lang);
        if (idx >= 0 && static_cast<size_t>(idx) < i18n::languages().size()) {
            g_app.lang = i18n::languages()[static_cast<size_t>(idx)].lang;
            g_app.settings.language = i18n::code(g_app.lang);
            save_settings_to_disk();
            relocalize_all();
        }
        return true;
    }
    if (code == BN_CLICKED) {
        if (id == ID_SET_TEMPLATE_BROWSE) {
            std::string dir;
            if (browse_folder(g_app.hwnd, trs("transfer.browse_folder"), &dir)) set_text(s_template_dir, dir);
            return true;
        }
        if (id == ID_SET_TEMPLATE_OPEN) {
            templates::ensure_dir(get_text(s_template_dir));
            open_in_explorer(get_text(s_template_dir));
            return true;
        }
        if (id == ID_SET_INSTALL_BROWSE) {
            std::string dir;
            if (browse_folder(g_app.hwnd, trs("transfer.browse_folder"), &dir)) set_text(s_install_dir, dir);
            return true;
        }
        if (id == ID_SET_OPEN_FOLDER) {
            std::wstring p = g_app.settingsPath;
            size_t slash = p.find_last_of(L"\\/");
            open_in_explorer(narrow(slash == std::wstring::npos ? p : p.substr(0, slash)));
            return true;
        }
        if (id == ID_SET_SAVE) {
            app::AppSettings ns = g_app.settings;
            std::string tdir = text::trim(get_text(s_template_dir));
            std::string idir = text::trim(get_text(s_install_dir));
            if (!tdir.empty()) ns.template_dir = tdir;
            if (!idir.empty()) ns.install_dir = idir;
            ns.terminal = terminal_id_from_index(combo_selected(s_terminal));
            ns.minimize_to_tray = is_checked(s_minimize);
            ns.autostart = is_checked(s_autostart);
            ns.start_minimized = is_checked(s_start_min);
            ns.show_tray_notifications = is_checked(s_notifications);
            ns.confirm_destructive = is_checked(s_confirm);
            g_app.settings = ns;
            apply_autostart_registry(ns.autostart);
            save_settings_to_disk();
            set_status(trs("settings.saved"));
            refresh_templates_list();
            return true;
        }
        return true;
    }
    return id >= ID_SET_LANG && id <= ID_SET_LBL_BASE + 10;
}

void on_show()
{
    populate_from_settings();
}

} // namespace

void settings_create()
{
    HWND parent = g_app.hwnd;
    for (int i = 0; i < 4; ++i) s_labels[i] = make_static(parent, ID_SET_LBL_BASE + i, "");
    s_lang = make_combo(parent, ID_SET_LANG, false);
    s_lang_hint = make_static(parent, ID_SET_LANG_HINT, "");
    s_template_dir = make_edit(parent, ID_SET_TEMPLATE_DIR);
    s_template_browse = make_button(parent, ID_SET_TEMPLATE_BROWSE, "");
    s_template_open = make_button(parent, ID_SET_TEMPLATE_OPEN, "");
    s_install_dir = make_edit(parent, ID_SET_INSTALL_DIR);
    s_install_browse = make_button(parent, ID_SET_INSTALL_BROWSE, "");
    s_terminal = make_combo(parent, ID_SET_TERMINAL, false);
    s_tray_title = make_static(parent, ID_SET_TRAY_TITLE, "", true);
    s_minimize = make_check(parent, ID_SET_MINIMIZE, "");
    s_autostart = make_check(parent, ID_SET_AUTOSTART, "");
    s_autostart_note = make_static(parent, ID_SET_AUTOSTART_NOTE, "");
    s_start_min = make_check(parent, ID_SET_START_MIN, "");
    s_notifications = make_check(parent, ID_SET_NOTIFICATIONS, "");
    s_confirm = make_check(parent, ID_SET_CONFIRM, "");
    s_save = make_button(parent, ID_SET_SAVE, "");
    s_open_folder = make_button(parent, ID_SET_OPEN_FOLDER, "");
    s_about = make_static(parent, ID_SET_ABOUT, "");

    g_page_hooks[PAGE_SETTINGS].layout = layout;
    g_page_hooks[PAGE_SETTINGS].relocalize = relocalize;
    g_page_hooks[PAGE_SETTINGS].on_show = on_show;
    g_page_hooks[PAGE_SETTINGS].command = handle_command;

    relocalize();
    populate_from_settings();
}
