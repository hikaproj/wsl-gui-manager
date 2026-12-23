// WSL GUI Manager - Application settings page (Fluent cards, theme selection)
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
    ID_SET_THEME = 1719,
    ID_SET_LBL_BASE = 1720,
    ID_SET_THEME_LABEL = 1725,
    ID_SET_THEME_HINT = 1726,
    ID_SET_APPEARANCE_TITLE = 1727,
    ID_SET_PATHS_TITLE = 1728,
};

HWND s_lang = nullptr;
HWND s_theme = nullptr;
HWND s_theme_label = nullptr;
HWND s_theme_hint = nullptr;
HWND s_appearance_title = nullptr;
HWND s_paths_title = nullptr;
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

int theme_index_from_mode(wsltheme::Mode m)
{
    switch (m) {
    case wsltheme::Mode::Light: return 1;
    case wsltheme::Mode::Dark: return 2;
    default: return 0;
    }
}

void populate_from_settings()
{
    int lang_idx = 0;
    for (size_t i = 0; i < i18n::languages().size(); ++i) {
        if (i18n::languages()[i].lang == g_app.lang) lang_idx = static_cast<int>(i);
    }
    combo_set_index(s_lang, lang_idx);
    combo_set_index(s_theme, theme_index_from_mode(wsltheme::parse_mode(g_app.settings.theme)));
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
    set_text(s_theme_label, trs("settings.theme"));
    set_text(s_theme_hint, trs("settings.theme_hint"));
    set_text(s_appearance_title, trs("settings.appearance_group"));
    set_text(s_paths_title, trs("settings.paths_group"));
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

    int cur_theme = combo_selected(s_theme);
    combo_reset(s_theme);
    combo_add(s_theme, trs("theme.system"));
    combo_add(s_theme, trs("theme.light"));
    combo_add(s_theme, trs("theme.dark"));
    combo_set_index(s_theme, cur_theme < 0 ? 0 : cur_theme);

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
    HWND host = g_app.hosts[PAGE_SETTINGS];
    int W = area.right - area.left;
    int x = area.left;
    int y = area.top;
    int gap = fl::scale_px(12);
    int pad = fl::scale_px(16);
    int field_h = ui_field_h();
    int btn_h = ui_button_h();
    int sec_h = fl::line_height_kind(fl::FK_SECTION) + fl::scale_px(2);
    int cap_h = fl::line_height_kind(fl::FK_CAPTION) + fl::scale_px(2);

    int left_w = (W - gap) * 56 / 100;
    if (left_w < fl::scale_px(220)) left_w = fl::scale_px(220);
    if (left_w > W - gap - fl::scale_px(220)) left_w = W - gap - fl::scale_px(220);
    if (left_w < fl::scale_px(160)) left_w = fl::scale_px(160);
    int rx = x + left_w + gap;
    int right_w = W - left_w - gap;
    if (right_w < fl::scale_px(200)) right_w = fl::scale_px(200);
    int inner = left_w - pad * 2;
    if (inner < fl::scale_px(140)) inner = fl::scale_px(140);

    // Card 1: Appearance (language + theme)
    int c1y = y;
    MoveWindow(s_appearance_title, x + pad, c1y + fl::scale_px(10), inner, sec_h, TRUE);
    int label_w = max_label_width({s_labels[0], s_theme_label}, fl::scale_px(90)) + fl::scale_px(10);
    if (label_w > inner - fl::scale_px(130)) label_w = inner - fl::scale_px(130);
    if (label_w < fl::scale_px(60)) label_w = fl::scale_px(60);
    int field_x = x + pad + label_w;
    int field_w = inner - label_w;
    if (field_w < fl::scale_px(90)) field_w = fl::scale_px(90);
    int combo_need = 0;
    for (const i18n::LangInfo& li : i18n::languages()) {
        int tw = text_w_for(s_lang, li.native_name);
        if (tw > combo_need) combo_need = tw;
    }
    const char* theme_keys[3] = {"theme.system", "theme.light", "theme.dark"};
    for (int i = 0; i < 3; ++i) {
        int tw = text_w_for(s_theme, trs(theme_keys[i]));
        if (tw > combo_need) combo_need = tw;
    }
    int combo_w = combo_need + fl::scale_px(52);
    if (combo_w < fl::scale_px(150)) combo_w = fl::scale_px(150);
    if (combo_w > field_w) combo_w = field_w;

    int r = c1y + fl::scale_px(10) + sec_h + fl::scale_px(10);
    move_label(s_labels[0], x + pad, r, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_lang, field_x, r, combo_w, fl::scale_px(200), TRUE);
    r += field_h + fl::scale_px(4);
    int h1 = wrap_h_for(s_lang_hint, inner);
    MoveWindow(s_lang_hint, x + pad, r, inner, h1, TRUE);
    r += h1 + fl::scale_px(10);
    move_label(s_theme_label, x + pad, r, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_theme, field_x, r, combo_w, fl::scale_px(200), TRUE);
    r += field_h + fl::scale_px(4);
    int h2 = wrap_h_for(s_theme_hint, inner);
    MoveWindow(s_theme_hint, x + pad, r, inner, h2, TRUE);
    int c1h = r + h2 + pad - c1y;
    fl::host_decor_card(host, x, c1y, left_w, c1h);

    // Card 2: Locations
    int c2y = c1y + c1h + gap;
    MoveWindow(s_paths_title, x + pad, c2y + fl::scale_px(10), inner, sec_h, TRUE);
    int brow_w = button_w_fit(s_template_browse, fl::scale_px(64));
    int open_w = button_w_fit(s_template_open, fl::scale_px(86));
    int install_brow_w = button_w_fit(s_install_browse, fl::scale_px(64));
    int r2 = c2y + fl::scale_px(10) + sec_h + fl::scale_px(10);
    move_label(s_labels[1], x + pad, r2, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_template_dir, field_x, r2, field_w, field_h, TRUE);
    r2 += field_h + fl::scale_px(6);
    MoveWindow(s_template_browse, field_x, r2, brow_w, btn_h, TRUE);
    if (brow_w + fl::scale_px(8) + open_w <= field_w) {
        MoveWindow(s_template_open, field_x + brow_w + fl::scale_px(8), r2, open_w, btn_h, TRUE);
        r2 += btn_h + fl::scale_px(10);
    } else {
        MoveWindow(s_template_open, field_x, r2 + btn_h + fl::scale_px(6), open_w, btn_h, TRUE);
        r2 += btn_h + fl::scale_px(6) + btn_h + fl::scale_px(10);
    }
    move_label(s_labels[2], x + pad, r2, field_h, label_w - fl::scale_px(6));
    int edit_w2 = field_w - install_brow_w - fl::scale_px(6);
    if (edit_w2 >= fl::scale_px(80)) {
        MoveWindow(s_install_dir, field_x, r2, edit_w2, field_h, TRUE);
        MoveWindow(s_install_browse, field_x + edit_w2 + fl::scale_px(6), r2, install_brow_w, field_h, TRUE);
        r2 += field_h;
    } else {
        MoveWindow(s_install_dir, field_x, r2, field_w, field_h, TRUE);
        r2 += field_h + fl::scale_px(6);
        MoveWindow(s_install_browse, field_x, r2, install_brow_w, btn_h, TRUE);
        r2 += btn_h;
    }
    int c2h = r2 + pad - c2y;
    fl::host_decor_card(host, x, c2y, left_w, c2h);

    // Card 3: Terminal
    int c3y = c2y + c2h + gap;
    int r3 = c3y + fl::scale_px(10);
    move_label(s_labels[3], x + pad, r3, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_terminal, field_x, r3, combo_w, fl::scale_px(200), TRUE);
    int c3h = r3 + field_h + pad - c3y;
    fl::host_decor_card(host, x, c3y, left_w, c3h);

    // Card 4: Tray behavior (right column)
    int rinner = right_w - pad * 2;
    if (rinner < fl::scale_px(140)) rinner = fl::scale_px(140);
    int c4y = y;
    MoveWindow(s_tray_title, rx + pad, c4y + fl::scale_px(10), rinner, sec_h, TRUE);
    int ty = c4y + fl::scale_px(10) + sec_h + fl::scale_px(10);
    auto place_check = [&](HWND chk) {
        int h = checkbox_h(chk, rinner);
        MoveWindow(chk, rx + pad, ty, rinner, h, TRUE);
        ty += h + fl::scale_px(4);
    };
    place_check(s_minimize);
    place_check(s_autostart);
    int note_indent = fl::scale_px(26);
    int note_w = rinner - note_indent;
    if (note_w < fl::scale_px(60)) note_w = fl::scale_px(60);
    int nh = wrap_h_for(s_autostart_note, note_w);
    MoveWindow(s_autostart_note, rx + pad + note_indent, ty, note_w, nh, TRUE);
    ty += nh + fl::scale_px(6);
    place_check(s_start_min);
    place_check(s_notifications);
    place_check(s_confirm);
    int c4h = ty + pad - c4y;
    fl::host_decor_card(host, rx, c4y, right_w, c4h);

    // Card 5: Actions
    int c5y = c4y + c4h + gap;
    std::vector<HWND> actions = {s_save, s_open_folder};
    int fb = flow_buttons(g_app.hwnd, actions, rx + pad, c5y + fl::scale_px(10), rx + right_w - pad, btn_h,
                          fl::scale_px(8), fl::scale_px(6));
    int about_h = wrap_h_for(s_about, rinner);
    int about_y = fb + fl::scale_px(8);
    MoveWindow(s_about, rx + pad, about_y, rinner, about_h, TRUE);
    int c5h = about_y + about_h + pad - c5y;
    fl::host_decor_card(host, rx, c5y, right_w, c5h);
    (void)cap_h;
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
    if (id == ID_SET_THEME && code == CBN_SELCHANGE) {
        int idx = combo_selected(s_theme);
        const char* codes[3] = {"system", "light", "dark"};
        if (idx >= 0 && idx < 3) {
            g_app.settings.theme = codes[idx];
            save_settings_to_disk();
            apply_theme_setting();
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
    return id >= ID_SET_LANG && id <= ID_SET_PATHS_TITLE;
}

void on_show()
{
    populate_from_settings();
}

} // namespace

void settings_create()
{
    HWND parent = g_app.hwnd;
    s_appearance_title = make_section(parent, ID_SET_APPEARANCE_TITLE, "");
    s_paths_title = make_section(parent, ID_SET_PATHS_TITLE, "");
    for (int i = 0; i < 4; ++i) s_labels[i] = make_static(parent, ID_SET_LBL_BASE + i, "");
    s_lang = make_combo(parent, ID_SET_LANG, false);
    s_theme_label = make_static(parent, ID_SET_THEME_LABEL, "");
    s_theme = make_combo(parent, ID_SET_THEME, false);
    s_lang_hint = make_caption(parent, ID_SET_LANG_HINT, "");
    s_theme_hint = make_caption(parent, ID_SET_THEME_HINT, "");
    s_template_dir = make_edit(parent, ID_SET_TEMPLATE_DIR);
    s_template_browse = make_button_style(parent, ID_SET_TEMPLATE_BROWSE, "", fl::BtnStyle::Secondary);
    s_template_open = make_button_style(parent, ID_SET_TEMPLATE_OPEN, "", fl::BtnStyle::Secondary);
    s_install_dir = make_edit(parent, ID_SET_INSTALL_DIR);
    s_install_browse = make_button_style(parent, ID_SET_INSTALL_BROWSE, "", fl::BtnStyle::Secondary);
    s_terminal = make_combo(parent, ID_SET_TERMINAL, false);
    s_tray_title = make_section(parent, ID_SET_TRAY_TITLE, "");
    s_minimize = make_check(parent, ID_SET_MINIMIZE, "");
    s_autostart = make_check(parent, ID_SET_AUTOSTART, "");
    s_autostart_note = make_caption(parent, ID_SET_AUTOSTART_NOTE, "");
    s_start_min = make_check(parent, ID_SET_START_MIN, "");
    s_notifications = make_check(parent, ID_SET_NOTIFICATIONS, "");
    s_confirm = make_check(parent, ID_SET_CONFIRM, "");
    s_save = make_button_style(parent, ID_SET_SAVE, "", fl::BtnStyle::Primary);
    s_open_folder = make_button_style(parent, ID_SET_OPEN_FOLDER, "", fl::BtnStyle::Secondary);
    s_about = make_caption(parent, ID_SET_ABOUT, "");

    g_page_hooks[PAGE_SETTINGS].layout = layout;
    g_page_hooks[PAGE_SETTINGS].relocalize = relocalize;
    g_page_hooks[PAGE_SETTINGS].on_show = on_show;
    g_page_hooks[PAGE_SETTINGS].command = handle_command;

    relocalize();
    populate_from_settings();
}
