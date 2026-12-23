// WSL GUI Manager - Fluent frame window, sidebar, dock, tray and async runner
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"
#include "fluent.h"

#include <windowsx.h>

#include <algorithm>
#include <cstdio>
#include <cwchar>

App g_app;
PageHooks g_page_hooks[PAGE_COUNT];

namespace {

constexpr int IDC_PREVIEW = 921;
constexpr int IDC_COPY = 922;
constexpr int IDC_CLEAR = 923;
constexpr int IDC_LOG = 924;
constexpr int IDC_COLLAPSE = 927;

const char* kTabKeys[PAGE_COUNT] = {
    "tab.dashboard", "tab.install", "tab.transfer", "tab.templates",
    "tab.mount", "tab.config", "tab.system", "tab.settings",
};

const char* kPageSubKeys[PAGE_COUNT] = {
    "page.dash.sub", "page.install.sub", "page.transfer.sub", "page.templates.sub",
    "page.mount.sub", "page.config.sub", "page.system.sub", "page.settings.sub",
};

const fl::Icon kNavIcons[PAGE_COUNT] = {
    fl::ICON_DASHBOARD, fl::ICON_INSTALL, fl::ICON_TRANSFER, fl::ICON_TEMPLATES,
    fl::ICON_MOUNT, fl::ICON_CONFIG, fl::ICON_SYSTEM, fl::ICON_SETTINGS,
};

void show_main_window_impl(bool activate);
void hide_to_tray_impl();
void relocalize_all_impl();
void layout_frame();
void layout_current_page_impl();
void apply_theme_setting_impl();
void set_dock_expanded_impl(bool expanded);

struct AsyncTask {
    std::string command_line;
    std::string label;
    bool log_output = true;
    DoneCallback on_done;
};

struct CompletedTask {
    AsyncTask* task = nullptr;
    proc::ProcessResult result;
};

void really_exit()
{
    g_app.exiting = true;
    if (g_app.trayAdded) {
        Shell_NotifyIconW(NIM_DELETE, &g_app.nid);
        g_app.trayAdded = false;
    }
    if (g_app.hwnd) {
        DestroyWindow(g_app.hwnd);
    }
}

void sync_app_fonts()
{
    const fl::FontSet& fs = fl::fonts();
    g_app.font = fs.body;
    g_app.fontBold = fs.bodyBold;
    g_app.fontTitle = fs.title;
    g_app.fontMono = fs.mono;
}

bool launch_process_w(const std::wstring& command_line, DWORD create_flags)
{
    if (command_line.empty()) return false;
    std::wstring cmd = command_line;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, create_flags, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return true;
    }
    return false;
}

std::vector<std::string> split_args(const std::string& cmd)
{
    std::vector<std::string> out;
    std::string cur;
    bool in_quote = false;
    for (size_t i = 0; i < cmd.size(); ++i) {
        char c = cmd[i];
        if (c == '"') {
            in_quote = !in_quote;
        } else if (!in_quote && (c == ' ' || c == '\t')) {
            if (!cur.empty()) {
                out.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::wstring base64_of_utf16(const std::wstring& text)
{
    std::vector<unsigned char> bytes;
    bytes.reserve(text.size() * 2);
    for (wchar_t c : text) {
        bytes.push_back(static_cast<unsigned char>(c & 0xFF));
        bytes.push_back(static_cast<unsigned char>((c >> 8) & 0xFF));
    }
    static const wchar_t* table = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::wstring out;
    size_t i = 0;
    while (i + 2 < bytes.size()) {
        unsigned v = (bytes[i] << 16) | (bytes[i + 1] << 8) | bytes[i + 2];
        out.push_back(table[(v >> 18) & 63]);
        out.push_back(table[(v >> 12) & 63]);
        out.push_back(table[(v >> 6) & 63]);
        out.push_back(table[v & 63]);
        i += 3;
    }
    if (i < bytes.size()) {
        unsigned v = bytes[i] << 16;
        if (i + 1 < bytes.size()) v |= bytes[i + 1] << 8;
        out.push_back(table[(v >> 18) & 63]);
        out.push_back(table[(v >> 12) & 63]);
        out.push_back(i + 1 < bytes.size() ? table[(v >> 6) & 63] : L'=');
        out.push_back(L'=');
    }
    return out;
}

std::wstring ps_single_quote(const std::string& arg)
{
    std::wstring w = widen(arg);
    std::wstring out = L"'";
    for (wchar_t c : w) {
        if (c == L'\'') {
            out += L"''";
        } else {
            out.push_back(c);
        }
    }
    out.push_back(L'\'');
    return out;
}

wsl::Command build_cui_command(const std::string& distro, const std::string& user, const std::string& cd,
                               const std::string& shell_type, const std::string& exec_cmd, bool system_mode)
{
    wsl::RunOptions r;
    if (system_mode) {
        r.system = true;
    } else {
        r.distribution = distro;
    }
    if (!user.empty()) r.user = user;
    if (!cd.empty()) r.cd = cd;
    if (!shell_type.empty()) r.shell_type = shell_type;
    if (!exec_cmd.empty()) {
        r.exec = true;
        r.command = split_args(exec_cmd);
        if (r.command.empty()) r.exec = false;
    }
    return wsl::run(r);
}

// ---------------------------------------------------------------------------
// Tray

void tray_add_icon()
{
    if (g_app.trayAdded || !g_app.hwnd) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_app.hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = tray::kTrayCallbackMessage;
    g_app.nid = nid;
    update_tray_icon_and_tip();
    Shell_NotifyIconW(NIM_ADD, &g_app.nid);
    g_app.trayAdded = true;
}

void show_tray_balloon_once(const char* text_key)
{
    if (!g_app.settings.show_tray_notifications || g_app.balloonShown || !g_app.trayAdded) return;
    NOTIFYICONDATAW nid = g_app.nid;
    nid.uFlags = NIF_INFO;
    std::wstring title = widen(trs("app.title"));
    std::wstring body = widen(trs(text_key));
    wcsncpy(nid.szInfoTitle, title.c_str(), ARRAYSIZE(nid.szInfoTitle) - 1);
    wcsncpy(nid.szInfo, body.c_str(), ARRAYSIZE(nid.szInfo) - 1);
    nid.dwInfoFlags = NIIF_INFO;
    nid.uTimeout = 8000;
    Shell_NotifyIconW(NIM_MODIFY, &nid);
    g_app.balloonShown = true;
}

void start_tray_timer()
{
    if (!g_app.trayTimer && g_app.hwnd) {
        g_app.trayTimer = SetTimer(g_app.hwnd, 1, 20000, nullptr);
    }
}

void stop_tray_timer()
{
    if (g_app.trayTimer && g_app.hwnd) {
        KillTimer(g_app.hwnd, 1);
        g_app.trayTimer = 0;
    }
}

std::string tray_label(const tray::TrayItem& item)
{
    if (item.literal_label) {
        return item.label_key;
    }
    return trs(item.label_key.c_str());
}

void append_menu_items(HMENU menu, const std::vector<tray::TrayItem>& items)
{
    for (const tray::TrayItem& it : items) {
        if (it.kind == tray::ItemKind::Separator) {
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            continue;
        }
        std::wstring label = widen(tray_label(it));
        if (it.kind == tray::ItemKind::Submenu) {
            HMENU sub = CreatePopupMenu();
            append_menu_items(sub, it.children);
            UINT flags = MF_POPUP;
            if (!it.enabled) flags |= MF_GRAYED;
            if (it.running) flags |= MF_CHECKED;
            AppendMenuW(menu, flags, reinterpret_cast<UINT_PTR>(sub), label.c_str());
        } else {
            UINT flags = MF_STRING;
            if (!it.enabled) flags |= MF_GRAYED;
            if (it.running) flags |= MF_CHECKED;
            if (it.cmd == tray::TrayCommand::ThemeSystem) {
                if (fl::theme_mode() == wsltheme::Mode::System) flags |= MF_CHECKED;
            } else if (it.cmd == tray::TrayCommand::ThemeLight) {
                if (fl::theme_mode() == wsltheme::Mode::Light) flags |= MF_CHECKED;
            } else if (it.cmd == tray::TrayCommand::ThemeDark) {
                if (fl::theme_mode() == wsltheme::Mode::Dark) flags |= MF_CHECKED;
            }
            AppendMenuW(menu, flags, static_cast<UINT_PTR>(it.id), label.c_str());
        }
    }
}

tray::TrayMenu build_current_tray_menu()
{
    std::vector<tray::TrayDistro> list;
    for (const wsl::Distro& d : g_app.distros) {
        tray::TrayDistro t;
        t.name = d.name;
        t.running = d.running;
        t.is_default = d.is_default;
        list.push_back(t);
    }
    return tray::build_menu(list);
}

void show_tray_menu()
{
    if (g_app.trayMenuOpen) return;
    g_app.trayMenuOpen = true;
    tray::TrayMenu model = build_current_tray_menu();
    HMENU menu = CreatePopupMenu();
    append_menu_items(menu, model.items);
    SetMenuDefaultItem(menu, tray::kIdOpenWindow, FALSE);
    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(g_app.hwnd);
    TrackPopupMenuEx(menu, TPM_RIGHTBUTTON | TPM_TOPALIGN, pt.x, pt.y, g_app.hwnd, nullptr);
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
    g_app.trayMenuOpen = false;
}

void apply_theme_from_menu(const char* mode_code)
{
    g_app.settings.theme = mode_code;
    save_settings_to_disk();
    apply_theme_setting_impl();
    if (g_app.currentPage == PAGE_SETTINGS && g_page_hooks[PAGE_SETTINGS].on_show) {
        g_page_hooks[PAGE_SETTINGS].on_show();
    }
}

void handle_tray_command_id(int id)
{
    tray::TrayMenu model = build_current_tray_menu();
    const tray::TrayItem* item = tray::find_item(model, id);
    if (!item || !item->enabled) return;
    switch (item->cmd) {
    case tray::TrayCommand::OpenWindow:
        show_main_window_impl(true);
        break;
    case tray::TrayCommand::DistroTerminal:
        launch_cui(item->distro, g_app.settings.terminal, "", "", "", "", false);
        break;
    case tray::TrayCommand::DistroStart: {
        wsl::RunOptions r;
        r.distribution = item->distro;
        r.exec = true;
        r.command = {"true"};
        run_wsl_async(wsl::run(r));
        break;
    }
    case tray::TrayCommand::DistroStop:
        run_wsl_async(wsl::terminate(item->distro));
        break;
    case tray::TrayCommand::DistroExplore:
        open_wsl_explorer(item->distro);
        break;
    case tray::TrayCommand::StopAll:
        run_wsl_async(wsl::shutdown());
        break;
    case tray::TrayCommand::OpenTemplates:
        show_main_window_impl(true);
        switch_page(PAGE_TEMPLATES);
        break;
    case tray::TrayCommand::OpenSettings:
        show_main_window_impl(true);
        switch_page(PAGE_SETTINGS);
        break;
    case tray::TrayCommand::ThemeSystem:
        apply_theme_from_menu("system");
        break;
    case tray::TrayCommand::ThemeLight:
        apply_theme_from_menu("light");
        break;
    case tray::TrayCommand::ThemeDark:
        apply_theme_from_menu("dark");
        break;
    case tray::TrayCommand::Exit:
        really_exit();
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// Frame creation, layout and painting

void create_hosts(HWND hwnd)
{
    for (int i = 0; i < PAGE_COUNT; ++i) {
        g_app.hosts[i] = CreateWindowExW(0, fl::kHostClass, L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 10, 10, hwnd,
                                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(3000 + i)), g_app.inst, nullptr);
    }
}

void create_frame_controls(HWND hwnd)
{
    g_app.previewEdit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_READONLY | ES_AUTOHSCROLL | WS_BORDER,
                                        0, 0, 10, 10, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PREVIEW)),
                                        g_app.inst, nullptr);
    if (g_app.previewEdit) {
        SetPropW(g_app.previewEdit, L"fl_preview", reinterpret_cast<HANDLE>(1));
        SetPropW(g_app.previewEdit, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
        fl::set_font_kind(g_app.previewEdit, fl::FK_MONO);
        SendMessageW(g_app.previewEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                     MAKELPARAM(fl::scale_px(8), fl::scale_px(8)));
    }
    g_app.logEdit = CreateWindowExW(0, L"EDIT", L"",
                                    WS_CHILD | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER | ES_NOHIDESEL,
                                    0, 0, 10, 10, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOG)),
                                    g_app.inst, nullptr);
    if (g_app.logEdit) {
        SetPropW(g_app.logEdit, L"fl_log", reinterpret_cast<HANDLE>(1));
        SetPropW(g_app.logEdit, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
        fl::set_font_kind(g_app.logEdit, fl::FK_MONO_SMALL);
        SendMessageW(g_app.logEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                     MAKELPARAM(fl::scale_px(8), fl::scale_px(8)));
    }
    g_app.copyBtn = make_button_style(hwnd, IDC_COPY, trs("btn.copy"), fl::BtnStyle::Subtle);
    if (g_app.copyBtn) fl::set_button_icon(g_app.copyBtn, fl::ICON_COPY);
    g_app.clearBtn = make_button_style(hwnd, IDC_CLEAR, trs("btn.clear"), fl::BtnStyle::Subtle);
    if (g_app.clearBtn) fl::set_button_icon(g_app.clearBtn, fl::ICON_CLEAR);
    g_app.collapseBtn = make_button_style(hwnd, IDC_COLLAPSE, trs("dock.expand"), fl::BtnStyle::Subtle);
    if (g_app.collapseBtn) fl::set_button_icon(g_app.collapseBtn, fl::ICON_CHEVRON_DOWN);
}

int header_button_width(HWND btn)
{
    std::wstring text = get_window_text_w(btn);
    HDC dc = GetDC(g_app.hwnd);
    int tw = fl::text_width(dc, text, fl::fonts().bodyBold);
    ReleaseDC(g_app.hwnd, dc);
    // Extra room for the optional leading icon (16 px + 6 px gap) and 13 px side padding.
    int w = tw + fl::scale_px(48);
    int minw = fl::scale_px(78);
    return w < minw ? minw : w;
}

void layout_frame()
{
    if (!g_app.hwnd) return;
    RECT rc{};
    GetClientRect(g_app.hwnd, &rc);
    int W = rc.right;
    int H = rc.bottom;
    int dpi = g_app.dpi;

    uilayout::FrameLayout f = uilayout::frame_layout(W, H, dpi, g_app.dockExpanded, W < fl::scale_px(1040));
    g_app.sidebarRect = {0, 0, f.sidebar_w, H};
    g_app.headerRect = {f.header.x, f.header.y, f.header.right(), f.header.bottom()};
    g_app.bodyRect = {f.body.x, f.body.y, f.body.right(), f.body.bottom()};
    g_app.dockRect = {f.dock.x, f.dock.y, f.dock.right(), f.dock.bottom()};
    g_app.contentRect = g_app.bodyRect;

    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_app.hosts[i]) {
            MoveWindow(g_app.hosts[i], f.body.x, f.body.y, f.body.w, f.body.h, TRUE);
        }
    }

    // Header action buttons (right aligned, creation order left to right)
    int btn_h = fl::scale_px(32);
    int gap = fl::scale_px(8);
    for (int p = 0; p < PAGE_COUNT; ++p) {
        std::vector<HWND>& btns = g_app.headerControls[p];
        if (btns.empty()) continue;
        bool visible = (p == g_app.currentPage);
        std::vector<int> widths(btns.size(), 0);
        int total = 0;
        for (size_t i = 0; i < btns.size(); ++i) {
            widths[i] = header_button_width(btns[i]);
            total += widths[i] + (i > 0 ? gap : 0);
        }
        if (visible) g_app.headerButtonsWidth = total;
        int x = f.header.right() - total;
        int y = f.header.y + (f.header.h - btn_h) / 2;
        for (size_t i = 0; i < btns.size(); ++i) {
            if (btns[i]) {
                MoveWindow(btns[i], x, y, widths[i], btn_h, TRUE);
                ShowWindow(btns[i], visible ? SW_SHOW : SW_HIDE);
            }
            x += widths[i] + gap;
        }
        if (!visible) {
            // keep measuring only for the active page
        }
    }

    // Dock controls
    int pad = fl::scale_px(16);
    int row_h = fl::scale_px(30);
    int dx = f.dock.x + pad;
    int dright = f.dock.right() - pad;
    int dy = f.dock.y + fl::scale_px(11);

    HDC dc = GetDC(g_app.hwnd);
    int label_w = fl::text_width(dc, widen(trs("lbl.command_preview")), fl::fonts().caption) + fl::scale_px(10);
    int pill_w = fl::scale_px(118);
    int copy_w = fl::text_width(dc, widen(trs("btn.copy")), fl::fonts().body) + fl::scale_px(42);
    if (copy_w < fl::scale_px(76)) copy_w = fl::scale_px(76);
    const char* collapse_key = g_app.dockExpanded ? "dock.collapse" : "dock.expand";
    int collapse_w = fl::text_width(dc, widen(trs(collapse_key)), fl::fonts().body) + fl::scale_px(44);
    if (collapse_w < fl::scale_px(88)) collapse_w = fl::scale_px(88);
    int clear_w = fl::text_width(dc, widen(trs("btn.clear")), fl::fonts().body) + fl::scale_px(42);
    if (clear_w < fl::scale_px(76)) clear_w = fl::scale_px(76);
    ReleaseDC(g_app.hwnd, dc);

    int preview_x = dx + label_w + fl::scale_px(4);
    int preview_w = dright - preview_x - pill_w - copy_w - collapse_w - fl::scale_px(8) * 3 - fl::scale_px(2);
    if (preview_w < fl::scale_px(80)) preview_w = fl::scale_px(80);
    g_app.previewLabelRect = {dx, dy, dx + label_w, dy + row_h};
    if (g_app.previewEdit) MoveWindow(g_app.previewEdit, preview_x, dy, preview_w, row_h, TRUE);
    g_app.pillRect = {preview_x + preview_w + fl::scale_px(8), dy, pill_w, row_h};
    if (g_app.copyBtn) MoveWindow(g_app.copyBtn, g_app.pillRect.right + fl::scale_px(8), dy, copy_w, row_h, TRUE);
    if (g_app.collapseBtn) {
        MoveWindow(g_app.collapseBtn, dright - collapse_w, dy, collapse_w, row_h, TRUE);
    }

    int log_label_y = dy + row_h + fl::scale_px(8);
    g_app.logLabelRect = {dx, log_label_y, dx + fl::scale_px(200), log_label_y + fl::scale_px(24)};
    if (g_app.clearBtn) {
        MoveWindow(g_app.clearBtn, dright - clear_w, log_label_y - fl::scale_px(2), clear_w, fl::scale_px(28), TRUE);
        ShowWindow(g_app.clearBtn, g_app.dockExpanded ? SW_SHOW : SW_HIDE);
    }
    if (g_app.logEdit) {
        int log_y = log_label_y + fl::scale_px(28);
        int log_h = f.dock.bottom() - fl::scale_px(10) - log_y;
        if (log_h < fl::scale_px(20)) log_h = fl::scale_px(20);
        MoveWindow(g_app.logEdit, dx, log_y, f.dock.w - pad * 2, log_h, TRUE);
        ShowWindow(g_app.logEdit, g_app.dockExpanded ? SW_SHOW : SW_HIDE);
    }
}

std::string side_theme_text()
{
    wsltheme::Mode m = fl::theme_mode();
    return trs("settings.theme") + ": " + trs(wsltheme::mode_key(m));
}

void paint_frame(HDC dc)
{
    RECT rc{};
    GetClientRect(g_app.hwnd, &rc);
    int W = rc.right;
    int H = rc.bottom;
    if (W <= 0 || H <= 0) return;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, W, H);
    HGDIOBJ oldbmp = SelectObject(mem, bmp);
    const fl::Palette& p = fl::palette();
    const fl::FontSet& fs = fl::fonts();
    int sidebar_w = g_app.sidebarRect.right;
    int icon_sz = fl::scale_px(30);
    float isz = static_cast<float>(fl::scale_px(18));

    {
        Gdiplus::Graphics g(mem);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.Clear(fl::col(p.window));

        // Sidebar
        fl::fill_rect(g, 0, 0, static_cast<float>(sidebar_w), static_cast<float>(H), fl::col(p.sidebar));
        fl::fill_rect(g, static_cast<float>(sidebar_w - 1), 0, 1.0f, static_cast<float>(H), fl::col(p.sidebarBorder));

        // App header block in sidebar
        uilayout::Rect app_area = uilayout::sidebar_app_area(sidebar_w, g_app.dpi);
        int title_x = app_area.x + icon_sz + fl::scale_px(10);
        Gdiplus::RectF title_rect(static_cast<float>(title_x), static_cast<float>(app_area.y - fl::scale_px(1)),
                                  static_cast<float>(sidebar_w - title_x - fl::scale_px(8)), static_cast<float>(fl::scale_px(24)));
        fl::text(g, mem, widen(trs("app.title")), title_rect, fs.title, fl::col(p.text), fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
        Gdiplus::RectF ver_rect(static_cast<float>(title_x), static_cast<float>(app_area.y + fl::scale_px(21)),
                                static_cast<float>(sidebar_w - title_x - fl::scale_px(8)), static_cast<float>(fl::scale_px(18)));
        std::wstring ver = L"v" + std::wstring(WSLGM_VERSION);
        fl::text(g, mem, ver, ver_rect, fs.caption, fl::col(p.textMuted), fl::TF_LEFT | fl::TF_VCENTER);

        // Nav items
        for (int i = 0; i < PAGE_COUNT; ++i) {
            uilayout::Rect r = uilayout::sidebar_nav_item(sidebar_w, H, i, g_app.dpi);
            bool active = (i == g_app.currentPage);
            bool hover = (i == g_app.hoverNav);
            Gdiplus::RectF rf(static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.w), static_cast<float>(r.h));
            if (active) {
                fl::fill_round(g, rf.X, rf.Y, rf.Width, rf.Height, static_cast<float>(fl::scale_px(6)), fl::col(p.accentSoft));
                fl::fill_round(g, rf.X, rf.Y + static_cast<float>(fl::scale_px(9)), static_cast<float>(fl::scale_px(3)),
                               rf.Height - static_cast<float>(fl::scale_px(18)), 1.5f, fl::col(p.accent));
            } else if (hover) {
                COLORREF hb = fl::is_dark() ? fl::blend(p.sidebar, RGB(255, 255, 255), 7) : fl::blend(p.sidebar, RGB(0, 0, 0), 5);
                fl::fill_round(g, rf.X, rf.Y, rf.Width, rf.Height, static_cast<float>(fl::scale_px(6)), fl::col(hb));
            }
            fl::draw_icon(g, kNavIcons[i], rf.X + static_cast<float>(fl::scale_px(13)), rf.Y + (rf.Height - isz) / 2.0f, isz,
                          fl::col(active ? p.accent : p.textSecondary), 1.7f);
            Gdiplus::RectF tr(rf.X + static_cast<float>(fl::scale_px(42)), rf.Y,
                              rf.Width - static_cast<float>(fl::scale_px(48)), rf.Height);
            fl::text(g, mem, widen(trs(kTabKeys[i])), tr, active ? fs.bodyBold : fs.body,
                     fl::col(active ? p.text : p.textSecondary), fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
        }

        // Theme switch button in sidebar
        uilayout::Rect tb = uilayout::sidebar_theme_button(sidebar_w, H, g_app.dpi);
        Gdiplus::RectF tbf(static_cast<float>(tb.x), static_cast<float>(tb.y), static_cast<float>(tb.w), static_cast<float>(tb.h));
        if (g_app.hoverTheme) {
            COLORREF hb = fl::is_dark() ? fl::blend(p.sidebar, RGB(255, 255, 255), 7) : fl::blend(p.sidebar, RGB(0, 0, 0), 5);
            fl::fill_round(g, tbf.X, tbf.Y, tbf.Width, tbf.Height, static_cast<float>(fl::scale_px(6)), fl::col(hb));
        }
        fl::draw_icon(g, fl::ICON_THEME, tbf.X + static_cast<float>(fl::scale_px(10)), tbf.Y + (tbf.Height - isz) / 2.0f, isz,
                      fl::col(p.textSecondary), 1.6f);
        Gdiplus::RectF tbr(tbf.X + static_cast<float>(fl::scale_px(36)), tbf.Y,
                           tbf.Width - static_cast<float>(fl::scale_px(40)), tbf.Height);
        fl::text(g, mem, widen(side_theme_text()), tbr, fs.caption, fl::col(p.textSecondary),
                 fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);

        // Running status + status message in sidebar bottom
        uilayout::Rect sa = uilayout::sidebar_status_area(sidebar_w, H, g_app.dpi);
        int total = static_cast<int>(g_app.distros.size());
        int running = 0;
        for (const wsl::Distro& d : g_app.distros) {
            if (d.running) ++running;
        }
        float dot = static_cast<float>(fl::scale_px(8));
        Gdiplus::SolidBrush dot_brush(fl::col(running > 0 ? p.success : p.textMuted));
        g.FillEllipse(&dot_brush, static_cast<float>(sa.x), static_cast<float>(sa.y + fl::scale_px(4)), dot, dot);
        Gdiplus::RectF sr(static_cast<float>(sa.x + fl::scale_px(14)), static_cast<float>(sa.y),
                          static_cast<float>(sa.w - fl::scale_px(14)), static_cast<float>(fl::scale_px(20)));
        fl::text(g, mem, widen(trf("side.running", {std::to_string(running), std::to_string(total)})), sr, fs.caption,
                 fl::col(p.textSecondary), fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
        if (!g_app.statusText.empty()) {
            Gdiplus::RectF msgr(static_cast<float>(sa.x), static_cast<float>(sa.y + fl::scale_px(22)),
                                static_cast<float>(sa.w), static_cast<float>(sa.h - fl::scale_px(22)));
            fl::text(g, mem, widen(g_app.statusText), msgr, fs.caption, fl::col(p.textMuted),
                     fl::TF_LEFT | fl::TF_WRAP | fl::TF_ELLIPSIS);
        }

        // Page header (title + subtitle)
        int text_w = g_app.headerRect.right - g_app.headerRect.left - g_app.headerButtonsWidth - fl::scale_px(16);
        if (text_w < fl::scale_px(120)) text_w = fl::scale_px(120);
        Gdiplus::RectF ht(static_cast<float>(g_app.headerRect.left), static_cast<float>(g_app.headerRect.top - fl::scale_px(2)),
                          static_cast<float>(text_w), static_cast<float>(fl::scale_px(32)));
        fl::text(g, mem, widen(trs(kTabKeys[g_app.currentPage])), ht, fs.heading, fl::col(p.text),
                 fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
        Gdiplus::RectF hs(static_cast<float>(g_app.headerRect.left), static_cast<float>(g_app.headerRect.top + fl::scale_px(30)),
                          static_cast<float>(text_w), static_cast<float>(fl::scale_px(22)));
        fl::text(g, mem, widen(trs(kPageSubKeys[g_app.currentPage])), hs, fs.caption, fl::col(p.textMuted),
                 fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);

        // Dock panel
        Gdiplus::RectF dr(static_cast<float>(g_app.dockRect.left), static_cast<float>(g_app.dockRect.top),
                          static_cast<float>(g_app.dockRect.right - g_app.dockRect.left),
                          static_cast<float>(g_app.dockRect.bottom - g_app.dockRect.top));
        fl::fill_round(g, dr.X + 0.5f, dr.Y + 0.5f, dr.Width - 1.0f, dr.Height - 1.0f, static_cast<float>(fl::scale_px(8)),
                       fl::col(p.surface));
        fl::stroke_round(g, dr.X + 0.5f, dr.Y + 0.5f, dr.Width - 1.0f, dr.Height - 1.0f, static_cast<float>(fl::scale_px(8)),
                         fl::col(p.border), 1.0f);

        fl::text(g, mem, widen(trs("lbl.command_preview")),
                 Gdiplus::RectF(static_cast<float>(g_app.previewLabelRect.left), static_cast<float>(g_app.previewLabelRect.top),
                                static_cast<float>(g_app.previewLabelRect.right - g_app.previewLabelRect.left),
                                static_cast<float>(g_app.previewLabelRect.bottom - g_app.previewLabelRect.top)),
                 fs.caption, fl::col(p.textSecondary), fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);

        // Status / exit-code pill
        COLORREF pill_bg = p.pillNeutralBg;
        COLORREF pill_fg = p.pillNeutralText;
        std::string pill_text = trs("status.ready");
        if (g_app.runningTasks > 0) {
            pill_bg = p.pillAccentBg;
            pill_fg = fl::is_dark() ? p.accent : p.accent;
            pill_text = trs("status.running_short");
        } else if (g_app.haveLastExit) {
            pill_bg = g_app.lastTaskOk ? p.pillSuccessBg : p.pillDangerBg;
            pill_fg = g_app.lastTaskOk ? p.pillSuccessText : p.pillDangerText;
            pill_text = trf("status.exit_code", {std::to_string(g_app.lastExitCode)});
        }
        Gdiplus::RectF pf(static_cast<float>(g_app.pillRect.left), static_cast<float>(g_app.pillRect.top + fl::scale_px(3)),
                          static_cast<float>(g_app.pillRect.right - g_app.pillRect.left),
                          static_cast<float>(g_app.pillRect.bottom - g_app.pillRect.top - fl::scale_px(6)));
        fl::fill_round(g, pf.X, pf.Y, pf.Width, pf.Height, pf.Height / 2.0f, fl::col(pill_bg));
        fl::text(g, mem, widen(pill_text), pf, fs.caption, fl::col(pill_fg),
                 fl::TF_CENTER | fl::TF_VCENTER | fl::TF_ELLIPSIS);

        if (g_app.dockExpanded) {
            fl::text(g, mem, widen(trs("lbl.output_log")),
                     Gdiplus::RectF(static_cast<float>(g_app.logLabelRect.left),
                                    static_cast<float>(g_app.logLabelRect.top),
                                    static_cast<float>(g_app.logLabelRect.right - g_app.logLabelRect.left),
                                    static_cast<float>(g_app.logLabelRect.bottom - g_app.logLabelRect.top)),
                     fs.caption, fl::col(p.textSecondary), fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
            // Indeterminate progress bar at the bottom edge while a command runs
            if (g_app.runningTasks > 0) {
                float bar_left = dr.X + static_cast<float>(fl::scale_px(12));
                float bar_right = dr.X + dr.Width - static_cast<float>(fl::scale_px(12));
                float avail = bar_right - bar_left;
                float bar_w = avail * 0.28f;
                float phase = static_cast<float>(GetTickCount() % 1400) / 1400.0f;
                float bx = bar_left + phase * (avail + bar_w) - bar_w;
                float clip_l = bx < bar_left ? bar_left : bx;
                float clip_r = bx + bar_w > bar_right ? bar_right : bx + bar_w;
                if (clip_r > clip_l) {
                    fl::fill_round(g, clip_l, dr.Y + dr.Height - static_cast<float>(fl::scale_px(7)), clip_r - clip_l,
                                   static_cast<float>(fl::scale_px(3)), 1.5f, fl::col(p.accent));
                }
            }
        }
    }

    // App icon (drawn after GDI+ so DrawIconEx works on the same memory DC)
    if (g_app.iconAppLarge) {
        uilayout::Rect app_area = uilayout::sidebar_app_area(sidebar_w, g_app.dpi);
        DrawIconEx(mem, app_area.x, app_area.y + fl::scale_px(2), g_app.iconAppLarge, icon_sz, icon_sz, 0, nullptr, DI_NORMAL);
    }

    BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldbmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

void layout_current_page_impl()
{
    if (!g_app.hwnd) return;
    int page = g_app.currentPage;
    HWND host = g_app.hosts[page];
    if (!host || !g_page_hooks[page].layout) return;
    RECT rc{};
    GetClientRect(host, &rc);
    for (int attempt = 0; attempt < 2; ++attempt) {
        int scroll = fl::host_scroll_y(host);
        fl::host_decor_reset(host);
        RECT area{0, -scroll, rc.right, rc.bottom};
        g_page_hooks[page].layout(area);
        int before = scroll;
        fl::host_update_metrics(host);
        if (fl::host_scroll_y(host) == before) break;
    }
    InvalidateRect(host, nullptr, FALSE);
}

void show_main_window_impl(bool activate)
{
    if (!g_app.hwnd) return;
    g_app.hiddenToTray = false;
    stop_tray_timer();
    if (IsIconic(g_app.hwnd)) {
        ShowWindow(g_app.hwnd, SW_RESTORE);
    } else {
        ShowWindow(g_app.hwnd, SW_SHOW);
    }
    if (activate) {
        SetForegroundWindow(g_app.hwnd);
    }
    layout_frame();
    layout_current_page_impl();
}

void hide_to_tray_impl()
{
    if (!g_app.hwnd) return;
    ShowWindow(g_app.hwnd, SW_HIDE);
    g_app.hiddenToTray = true;
    tray_add_icon();
    show_tray_balloon_once("msg.tray_minimized_body");
    start_tray_timer();
}

void relocalize_all_impl()
{
    if (!g_app.hwnd) return;
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_page_hooks[i].relocalize) g_page_hooks[i].relocalize();
    }
    if (g_app.copyBtn) SetWindowTextW(g_app.copyBtn, widen(trs("btn.copy")).c_str());
    if (g_app.clearBtn) SetWindowTextW(g_app.clearBtn, widen(trs("btn.clear")).c_str());
    if (g_app.collapseBtn) {
        SetWindowTextW(g_app.collapseBtn, widen(trs(g_app.dockExpanded ? "dock.collapse" : "dock.expand")).c_str());
        fl::set_button_icon(g_app.collapseBtn, g_app.dockExpanded ? fl::ICON_CHEVRON_UP : fl::ICON_CHEVRON_DOWN);
    }
    SetWindowTextW(g_app.hwnd, widen(trs("app.title")).c_str());
    update_tray_icon_and_tip();
    layout_frame();
    layout_current_page_impl();
    InvalidateRect(g_app.hwnd, nullptr, FALSE);
}

void apply_theme_setting_impl()
{
    wsltheme::Mode mode = wsltheme::parse_mode(g_app.settings.theme);
    fl::set_theme_mode(mode);
    fl::apply_window_chrome(g_app.hwnd);
    fl::apply_theme_recursive(g_app.hwnd);
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_app.hosts[i]) InvalidateRect(g_app.hosts[i], nullptr, TRUE);
    }
    layout_current_page_impl();
    InvalidateRect(g_app.hwnd, nullptr, TRUE);
}

void set_dock_expanded_impl(bool expanded)
{
    if (g_app.dockExpanded == expanded) return;
    g_app.dockExpanded = expanded;
    if (g_app.collapseBtn) {
        SetWindowTextW(g_app.collapseBtn, widen(trs(expanded ? "dock.collapse" : "dock.expand")).c_str());
        fl::set_button_icon(g_app.collapseBtn, expanded ? fl::ICON_CHEVRON_UP : fl::ICON_CHEVRON_DOWN);
    }
    layout_frame();
    layout_current_page_impl();
    InvalidateRect(g_app.hwnd, nullptr, FALSE);
}

void on_task_completed(CompletedTask* ct)
{
    if (!ct) return;
    AsyncTask* task = ct->task;
    const proc::ProcessResult& r = ct->result;
    if (task->log_output) {
        std::string decoded = text::decode_console(r.output);
        if (!decoded.empty()) {
            log_append(decoded);
        }
        if (r.timed_out) {
            log_append("[timeout]");
        }
        if (!r.started) {
            set_status(trf("status.failed", {"-1"}));
        } else if (r.exit_code == 0 && !r.timed_out) {
            set_status(trf("status.done", {std::to_string(r.exit_code)}));
        } else {
            set_status(trf("status.failed", {std::to_string(r.exit_code)}));
        }
    } else if (!r.started || r.timed_out || r.exit_code != 0) {
        set_status(trf("status.failed", {std::to_string(r.exit_code)}));
    }
    if (g_app.runningTasks > 0) --g_app.runningTasks;
    g_app.haveLastExit = true;
    g_app.lastTaskOk = r.started && !r.timed_out && r.exit_code == 0;
    g_app.lastExitCode = r.started ? r.exit_code : -1;
    if (g_app.runningTasks == 0 && g_app.progressTimer) {
        KillTimer(g_app.hwnd, 2);
        g_app.progressTimer = 0;
    }
    if (task->on_done) {
        task->on_done(r);
    }
    delete task;
    delete ct;
    if (g_app.hwnd) InvalidateRect(g_app.hwnd, nullptr, FALSE);
}

bool handle_listview_customdraw(NMHDR* hdr, LRESULT* out)
{
    if (!hdr || hdr->code != NM_CUSTOMDRAW) return false;
    wchar_t cls[32] = {0};
    GetClassNameW(hdr->hwndFrom, cls, 31);
    if (lstrcmpiW(cls, WC_LISTVIEWW) != 0) return false;
    NMLVCUSTOMDRAW* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(hdr);
    if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) {
        if (out) *out = CDRF_NOTIFYITEMDRAW;
        return true;
    }
    if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
        const fl::Palette& p = fl::palette();
        bool sel = (cd->nmcd.uItemState & CDIS_SELECTED) != 0;
        cd->clrText = p.text;
        cd->clrTextBk = sel ? p.selectedBg : p.surface;
        if (out) *out = CDRF_NEWFONT;
        return true;
    }
    return false;
}

void open_nav_from_point(const POINT& pt)
{
    int sidebar_w = g_app.sidebarRect.right;
    if (pt.x < 0 || pt.x >= sidebar_w) return;
    RECT rc{};
    GetClientRect(g_app.hwnd, &rc);
    for (int i = 0; i < PAGE_COUNT; ++i) {
        uilayout::Rect r = uilayout::sidebar_nav_item(sidebar_w, rc.bottom, i, g_app.dpi);
        if (r.contains(pt.x, pt.y)) {
            switch_page(i);
            return;
        }
    }
    uilayout::Rect tb = uilayout::sidebar_theme_button(sidebar_w, rc.bottom, g_app.dpi);
    if (tb.contains(pt.x, pt.y)) {
        wsltheme::Mode next = wsltheme::next_mode(fl::theme_mode());
        g_app.settings.theme = wsltheme::mode_code(next);
        save_settings_to_disk();
        apply_theme_setting_impl();
        if (g_app.currentPage == PAGE_SETTINGS && g_page_hooks[PAGE_SETTINGS].on_show) {
            g_page_hooks[PAGE_SETTINGS].on_show();
        }
    }
}

LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        g_app.hwnd = hwnd;
        g_app.taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
        create_hosts(hwnd);
        create_frame_controls(hwnd);
        for (int p = 0; p < PAGE_COUNT; ++p) {
            if (g_page_hooks[p].create) {
                g_build_parent = g_app.hosts[p];
                g_building_page = p;
                g_page_hooks[p].create();
                g_building_page = -1;
                g_build_parent = nullptr;
            }
        }
        fl::apply_window_chrome(hwnd);
        fl::apply_theme_recursive(hwnd);
        relocalize_all_impl();
        layout_frame();
        switch_page(PAGE_DASHBOARD);
        return 0;
    }
    case WM_SIZE: {
        if (wp == SIZE_MINIMIZED) {
            if (g_app.settings.minimize_to_tray && !g_app.exiting) {
                hide_to_tray_impl();
            }
            return 0;
        }
        layout_frame();
        layout_current_page_impl();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lp);
        mmi->ptMinTrackSize.x = fl::scale_px(900);
        mmi->ptMinTrackSize.y = fl::scale_px(600);
        return 0;
    }
    case WM_DPICHANGED: {
        UINT new_dpi = HIWORD(wp);
        if (new_dpi != 0) {
            g_app.dpi = static_cast<int>(new_dpi);
            fl::rebuild_fonts(g_app.dpi);
            sync_app_fonts();
            apply_fonts_all();
            fl::apply_theme_recursive(hwnd);
            RECT* suggested = reinterpret_cast<RECT*>(lp);
            if (suggested) {
                SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                             suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            layout_frame();
            layout_current_page_impl();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        paint_frame(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR:
        return reinterpret_cast<LRESULT>(fl::ctl_color(reinterpret_cast<HDC>(wp), reinterpret_cast<HWND>(lp), msg));
    case WM_SETTINGCHANGE: {
        if (lp && lstrcmpiW(reinterpret_cast<const wchar_t*>(lp), L"ImmersiveColorSet") == 0) {
            if (fl::theme_mode() == wsltheme::Mode::System) {
                fl::refresh_system_state();
                fl::set_theme_mode(fl::theme_mode());
                fl::apply_window_chrome(hwnd);
                fl::apply_theme_recursive(hwnd);
                for (int i = 0; i < PAGE_COUNT; ++i) {
                    if (g_app.hosts[i]) InvalidateRect(g_app.hosts[i], nullptr, TRUE);
                }
                InvalidateRect(hwnd, nullptr, TRUE);
            }
        }
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        int code = HIWORD(wp);
        HWND ctrl = reinterpret_cast<HWND>(lp);
        if (id == IDC_COPY && code == BN_CLICKED) {
            set_clipboard_text(g_app.previewCommand);
            set_status(trs("status.copied"));
            return 0;
        }
        if (id == IDC_CLEAR && code == BN_CLICKED) {
            log_clear();
            return 0;
        }
        if (id == IDC_COLLAPSE && code == BN_CLICKED) {
            g_app.dockUserToggled = true;
            set_dock_expanded_impl(!g_app.dockExpanded);
            return 0;
        }
        if (id >= 40000) {
            if (code == 0 || code == BN_CLICKED) handle_tray_command_id(id);
            return 0;
        }
        int page = g_app.currentPage;
        if (g_page_hooks[page].command && g_page_hooks[page].command(ctrl, id, code)) {
            return 0;
        }
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR* hdr = reinterpret_cast<NMHDR*>(lp);
        LRESULT res = 0;
        if (handle_listview_customdraw(hdr, &res)) {
            return res;
        }
        int page = g_app.currentPage;
        if (hdr && g_page_hooks[page].notify && g_page_hooks[page].notify(hdr, &res)) {
            return res;
        }
        break;
    }
    case WM_MOUSEMOVE: {
        POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        int old_hover = g_app.hoverNav;
        bool old_theme = g_app.hoverTheme;
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int sidebar_w = g_app.sidebarRect.right;
        g_app.hoverNav = -1;
        g_app.hoverTheme = false;
        if (pt.x >= 0 && pt.x < sidebar_w) {
            for (int i = 0; i < PAGE_COUNT; ++i) {
                uilayout::Rect r = uilayout::sidebar_nav_item(sidebar_w, rc.bottom, i, g_app.dpi);
                if (r.contains(pt.x, pt.y)) {
                    g_app.hoverNav = i;
                    break;
                }
            }
            uilayout::Rect tb = uilayout::sidebar_theme_button(sidebar_w, rc.bottom, g_app.dpi);
            if (tb.contains(pt.x, pt.y)) g_app.hoverTheme = true;
        }
        if (!g_app.sidebarMouseTracked) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            g_app.sidebarMouseTracked = true;
        }
        if (old_hover != g_app.hoverNav || old_theme != g_app.hoverTheme) {
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        g_app.sidebarMouseTracked = false;
        if (g_app.hoverNav != -1 || g_app.hoverTheme) {
            g_app.hoverNav = -1;
            g_app.hoverTheme = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP: {
        POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        open_nav_from_point(pt);
        return 0;
    }
    case WM_SETCURSOR: {
        if (LOWORD(lp) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            int sidebar_w = g_app.sidebarRect.right;
            RECT rc{};
            GetClientRect(hwnd, &rc);
            bool hand = false;
            for (int i = 0; i < PAGE_COUNT && !hand; ++i) {
                hand = uilayout::sidebar_nav_item(sidebar_w, rc.bottom, i, g_app.dpi).contains(pt.x, pt.y);
            }
            if (uilayout::sidebar_theme_button(sidebar_w, rc.bottom, g_app.dpi).contains(pt.x, pt.y)) hand = true;
            if (hand) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;
    }
    case WM_APP + 120: { // kMsgHostRelayout from a page host after scrolling
        if (reinterpret_cast<HWND>(lp) == g_app.hosts[g_app.currentPage]) {
            layout_current_page_impl();
        }
        return 0;
    }
    case WM_CLOSE: {
        if (!g_app.exiting && g_app.settings.minimize_to_tray) {
            hide_to_tray_impl();
            return 0;
        }
        g_app.exiting = true;
        DestroyWindow(hwnd);
        return 0;
    }
    case WM_DESTROY: {
        stop_tray_timer();
        if (g_app.progressTimer) {
            KillTimer(hwnd, 2);
            g_app.progressTimer = 0;
        }
        if (g_app.trayAdded) {
            Shell_NotifyIconW(NIM_DELETE, &g_app.nid);
            g_app.trayAdded = false;
        }
        PostQuitMessage(0);
        return 0;
    }
    case WM_TIMER: {
        if (wp == 1) {
            if (g_app.hiddenToTray) {
                refresh_distros();
            }
            return 0;
        }
        if (wp == 2) {
            if (g_app.runningTasks > 0) {
                InvalidateRect(hwnd, &g_app.dockRect, FALSE);
            }
            return 0;
        }
        break;
    }
    case WM_ENDSESSION:
        g_app.exiting = true;
        return 0;
    default:
        break;
    }
    if (g_app.taskbarCreatedMsg != 0 && msg == g_app.taskbarCreatedMsg) {
        g_app.trayAdded = false;
        tray_add_icon();
        return 0;
    }
    if (msg == tray::kTrayCallbackMessage) {
        UINT ev = static_cast<UINT>(lp);
        if (ev == WM_LBUTTONUP || ev == WM_LBUTTONDBLCLK || ev == NIN_BALLOONUSERCLICK || ev == NIN_SELECT ||
            ev == NIN_KEYSELECT) {
            show_main_window_impl(true);
        } else if (ev == WM_RBUTTONUP || ev == WM_CONTEXTMENU) {
            show_tray_menu();
        }
        return 0;
    }
    if (msg == tray::kRunDoneMessage) {
        on_task_completed(reinterpret_cast<CompletedTask*>(lp));
        return 0;
    }
    if (msg == tray::kIdWindowRestoreMessage) {
        show_main_window_impl(true);
        return 0;
    }
    if (msg == static_cast<UINT>(tray::kQuitMessage)) {
        really_exit();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

DWORD WINAPI worker_proc(LPVOID param)
{
    AsyncTask* task = reinterpret_cast<AsyncTask*>(param);
    proc::ProcessResult res = proc::run_command_line(task->command_line, 1800000);
    CompletedTask* ct = new CompletedTask();
    ct->task = task;
    ct->result = res;
    PostMessageW(g_app.hwnd, tray::kRunDoneMessage, 0, reinterpret_cast<LPARAM>(ct));
    return 0;
}

void query_registry_metadata()
{
    HKEY lxss = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss", 0, KEY_READ, &lxss) == ERROR_SUCCESS) {
        DWORD dv = 0;
        DWORD dv_size = sizeof(dv);
        DWORD dv_type = 0;
        if (RegQueryValueExW(lxss, L"DefaultVersion", nullptr, &dv_type, reinterpret_cast<BYTE*>(&dv), &dv_size) == ERROR_SUCCESS &&
            dv_type == REG_DWORD) {
            g_app.defaultWslVersion = static_cast<int>(dv);
        }
        wchar_t subname[256];
        for (DWORD idx = 0;; ++idx) {
            DWORD len = 256;
            LONG rc = RegEnumKeyExW(lxss, idx, subname, &len, nullptr, nullptr, nullptr, nullptr);
            if (rc != ERROR_SUCCESS) break;
            HKEY sub = nullptr;
            if (RegOpenKeyExW(lxss, subname, 0, KEY_READ, &sub) != ERROR_SUCCESS) continue;
            wchar_t distroname[256] = {0};
            DWORD type = 0;
            DWORD cb = sizeof(distroname);
            if (RegQueryValueExW(sub, L"DistributionName", nullptr, &type, reinterpret_cast<BYTE*>(distroname), &cb) != ERROR_SUCCESS ||
                type != REG_SZ) {
                RegCloseKey(sub);
                continue;
            }
            std::string name = narrow(distroname);
            std::wstring base_path_w;
            wchar_t pathbuf[2048] = {0};
            cb = sizeof(pathbuf);
            if (RegQueryValueExW(sub, L"BasePath", nullptr, &type, reinterpret_cast<BYTE*>(pathbuf), &cb) == ERROR_SUCCESS &&
                type == REG_SZ) {
                base_path_w = pathbuf;
            }
            RegCloseKey(sub);
            for (wsl::Distro& d : g_app.distros) {
                if (d.name == name) {
                    if (!base_path_w.empty()) {
                        d.base_path = narrow(base_path_w);
                        std::wstring vhdx = base_path_w;
                        if (!vhdx.empty() && vhdx.back() != L'\\') vhdx.push_back(L'\\');
                        vhdx += L"ext4.vhdx";
                        d.disk_path = narrow(vhdx);
                        WIN32_FILE_ATTRIBUTE_DATA fad{};
                        if (GetFileAttributesExW(vhdx.c_str(), GetFileExInfoStandard, &fad)) {
                            d.disk_size_bytes = (static_cast<uint64_t>(fad.nFileSizeHigh) << 32) | static_cast<uint64_t>(fad.nFileSizeLow);
                        }
                    }
                    break;
                }
            }
        }
        RegCloseKey(lxss);
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Public API

void show_main_window(bool activate) { show_main_window_impl(activate); }
void hide_to_tray() { hide_to_tray_impl(); }
void relocalize_all() { relocalize_all_impl(); }
void apply_theme_setting() { apply_theme_setting_impl(); }
void layout_current_page() { layout_current_page_impl(); }
void set_dock_expanded(bool expanded) { set_dock_expanded_impl(expanded); }

std::string trs(const char* key)
{
    return std::string(i18n::tr(g_app.lang, key));
}

std::string trf(const char* key, std::initializer_list<std::string> args)
{
    std::vector<std::string> v(args);
    return i18n::trf(g_app.lang, key, v);
}

void set_status(const std::string& text)
{
    g_app.statusText = text;
    if (g_app.hwnd && !g_app.hiddenToTray) {
        InvalidateRect(g_app.hwnd, nullptr, FALSE);
    }
}

void log_append(const std::string& text)
{
    if (!g_app.logEdit) return;
    std::string t = text;
    while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
    if (t.empty()) return;
    std::string converted;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\n') {
            converted += "\r\n";
        } else if (t[i] != '\r') {
            converted.push_back(t[i]);
        }
    }
    converted += "\r\n";
    g_app.logBuffer += converted;
    if (g_app.logBuffer.size() > 60000) {
        g_app.logBuffer.erase(0, g_app.logBuffer.size() - 45000);
        set_text(g_app.logEdit, g_app.logBuffer);
        int wlen = GetWindowTextLengthW(g_app.logEdit);
        SendMessageW(g_app.logEdit, EM_SETSEL, static_cast<WPARAM>(wlen), static_cast<LPARAM>(wlen));
    } else {
        int len = GetWindowTextLengthW(g_app.logEdit);
        SendMessageW(g_app.logEdit, EM_SETSEL, static_cast<WPARAM>(len), static_cast<LPARAM>(len));
        std::wstring w = widen(converted);
        SendMessageW(g_app.logEdit, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(w.c_str()));
    }
    SendMessageW(g_app.logEdit, EM_SCROLLCARET, 0, 0);
}

void log_clear()
{
    g_app.logBuffer.clear();
    if (g_app.logEdit) SetWindowTextW(g_app.logEdit, L"");
}

void set_preview(const std::string& command)
{
    g_app.previewCommand = command;
    set_text(g_app.previewEdit, command);
}

bool is_checked(HWND h)
{
    return h && SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void set_checked(HWND h, bool v)
{
    if (h) SendMessageW(h, BM_SETCHECK, v ? BST_CHECKED : BST_UNCHECKED, 0);
}

void enable_ctrl(HWND h, bool enabled)
{
    if (h) EnableWindow(h, enabled ? TRUE : FALSE);
}

HWND make_header_button(int page, int id, const std::string& text, fl::BtnStyle style)
{
    HWND h = CreateWindowExW(0, fl::kButtonClass, widen(text).c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0,
                             fl::scale_px(80), fl::scale_px(32), g_app.hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    if (h) {
        fl::set_button_style(h, style);
        fl::set_font_kind(h, fl::FK_BODY);
        if (page >= 0 && page < PAGE_COUNT) g_app.headerControls[page].push_back(h);
    }
    return h;
}

void register_page_control(HWND hwnd, int page)
{
    if (hwnd && page >= 0 && page < PAGE_COUNT) {
        g_app.pageControls[page].push_back(hwnd);
    }
}

void recreate_fonts()
{
    fl::rebuild_fonts(g_app.dpi);
    sync_app_fonts();
}

void apply_fonts_all()
{
    if (g_app.hwnd) EnumChildWindows(g_app.hwnd, [](HWND child, LPARAM) -> BOOL {
        fl::apply_font_to_control(child);
        return TRUE;
    }, 0);
}

void switch_page(int page)
{
    if (page < 0 || page >= PAGE_COUNT) return;
    g_app.currentPage = page;
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_app.hosts[i]) ShowWindow(g_app.hosts[i], i == page ? SW_SHOW : SW_HIDE);
    }
    fl::host_set_scroll_y(g_app.hosts[page], fl::host_scroll_y(g_app.hosts[page]));
    layout_frame();
    layout_current_page_impl();
    if (g_page_hooks[page].on_show) g_page_hooks[page].on_show();
    InvalidateRect(g_app.hwnd, nullptr, FALSE);
}

void run_command_async(const std::string& command_line, const std::string& label, DoneCallback on_done, bool log_output)
{
    AsyncTask* task = new AsyncTask();
    task->command_line = command_line;
    task->label = label;
    task->log_output = log_output;
    task->on_done = std::move(on_done);
    if (log_output) {
        if (!g_app.dockExpanded && g_app.hwnd) {
            set_dock_expanded_impl(true);
        }
        set_status(trf("status.running_cmd", {label.empty() ? command_line : label}));
        log_append("> " + (label.empty() ? command_line : label));
    }
    ++g_app.runningTasks;
    if (g_app.hwnd && !g_app.progressTimer) {
        g_app.progressTimer = SetTimer(g_app.hwnd, 2, 33, nullptr);
    }
    if (g_app.hwnd) InvalidateRect(g_app.hwnd, &g_app.dockRect, FALSE);
    HANDLE h = CreateThread(nullptr, 0, worker_proc, task, 0, nullptr);
    if (h) {
        CloseHandle(h);
    } else {
        delete task;
        if (g_app.runningTasks > 0) --g_app.runningTasks;
        set_status(trf("status.failed", {"-1"}));
    }
}

void run_wsl_async(const wsl::Command& cmd, DoneCallback on_done, bool log_output, bool refresh_after)
{
    std::string exec = cmd.to_string(narrow(g_app.wslExe));
    std::string display = cmd.to_string("wsl.exe");
    run_command_async(exec, display, [on_done, refresh_after](const proc::ProcessResult& r) {
        if (on_done) on_done(r);
        if (refresh_after) refresh_distros();
    }, log_output);
}

void refresh_distros()
{
    if (g_app.distrosLoading) {
        g_app.distrosQueued = true;
        return;
    }
    g_app.distrosLoading = true;
    wsl::ListOptions opt;
    opt.verbose = true;
    wsl::Command cmd = wsl::list(opt);
    std::string exec = cmd.to_string(narrow(g_app.wslExe));
    run_command_async(exec, "wsl.exe --list --verbose", [](const proc::ProcessResult& r) {
        g_app.distrosLoading = false;
        if (r.started && !r.timed_out) {
            std::string decoded = text::decode_console(r.output);
            g_app.distros = wsl::parse_list_verbose(decoded);
            query_registry_metadata();
            notify_pages_distros();
            update_tray_icon_and_tip();
            if (g_app.hwnd) InvalidateRect(g_app.hwnd, nullptr, FALSE);
        }
        if (g_app.distrosQueued) {
            g_app.distrosQueued = false;
            refresh_distros();
        }
    }, false);
}

void refresh_online()
{
    if (g_app.onlineLoading) {
        g_app.onlineQueued = true;
        return;
    }
    g_app.onlineLoading = true;
    wsl::ListOptions opt;
    opt.online = true;
    wsl::Command cmd = wsl::list(opt);
    std::string exec = cmd.to_string(narrow(g_app.wslExe));
    run_command_async(exec, "wsl.exe --list --online", [](const proc::ProcessResult& r) {
        g_app.onlineLoading = false;
        if (r.started && !r.timed_out) {
            std::string decoded = text::decode_console(r.output);
            g_app.online = wsl::parse_list_online(decoded);
            notify_pages_online();
        }
        if (g_app.onlineQueued) {
            g_app.onlineQueued = false;
            refresh_online();
        }
    }, false);
}

void refresh_templates_list()
{
    g_app.templatesList = templates::scan(g_app.settings.template_dir);
    notify_pages_templates();
}

void notify_pages_distros()
{
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_page_hooks[i].on_distros) g_page_hooks[i].on_distros();
    }
}

void notify_pages_online()
{
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_page_hooks[i].on_online) g_page_hooks[i].on_online();
    }
}

void notify_pages_templates()
{
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (g_page_hooks[i].on_templates) g_page_hooks[i].on_templates();
    }
}

void update_tray_icon_and_tip()
{
    int total = static_cast<int>(g_app.distros.size());
    int running = 0;
    for (const wsl::Distro& d : g_app.distros) {
        if (d.running) ++running;
    }
    g_app.nid.hIcon = running > 0 ? g_app.iconTrayRunning : g_app.iconTrayStopped;
    std::string tip = trf("tray.tooltip", {std::to_string(running), std::to_string(total)});
    std::wstring wtip = widen(tip);
    wcsncpy(g_app.nid.szTip, wtip.c_str(), ARRAYSIZE(g_app.nid.szTip) - 1);
    g_app.nid.szTip[ARRAYSIZE(g_app.nid.szTip) - 1] = L'\0';
    if (g_app.trayAdded) {
        NOTIFYICONDATAW nid = g_app.nid;
        nid.uFlags = NIF_ICON | NIF_TIP;
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
}

void save_settings_to_disk()
{
    if (g_app.settingsPath.empty()) return;
    app::save_settings(narrow(g_app.settingsPath), g_app.settings);
}

void apply_autostart_registry(bool enable)
{
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0,
                        KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS) {
        return;
    }
    std::wstring value_name = widen(tray::kAutostartValueName);
    if (enable) {
        std::string cmd = tray::autostart_command_line(narrow(g_app.exePath));
        std::wstring wcmd = widen(cmd);
        RegSetValueExW(key, value_name.c_str(), 0, REG_SZ, reinterpret_cast<const BYTE*>(wcmd.c_str()),
                       static_cast<DWORD>((wcmd.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, value_name.c_str());
    }
    RegCloseKey(key);
}

std::string build_cui_command_preview(const std::string& distro, const std::string& terminal, const std::string& user,
                                      const std::string& cd, const std::string& shell_type, const std::string& exec_cmd,
                                      bool system_mode)
{
    (void)terminal;
    return build_cui_command(distro, user, cd, shell_type, exec_cmd, system_mode).to_string("wsl.exe");
}

void launch_cui(const std::string& distro, const std::string& terminal, const std::string& user, const std::string& cd,
                const std::string& shell_type, const std::string& exec_cmd, bool system_mode)
{
    wsl::Command cmd = build_cui_command(distro, user, cd, shell_type, exec_cmd, system_mode);
    std::string term = terminal.empty() ? "wt.exe" : terminal;
    bool launched = false;
    if (term == "wt.exe") {
        std::vector<std::string> args;
        args.push_back("new-tab");
        args.push_back("--title");
        args.push_back(system_mode ? "WSL" : distro);
        args.push_back(narrow(g_app.wslExe));
        for (const std::string& a : cmd.args) args.push_back(a);
        std::wstring wt = widen(wsl::join_command_line("wt.exe", args));
        launched = launch_process_w(wt, 0);
    } else if (term == "pwsh.exe" || term == "powershell.exe") {
        std::wstring script = L"& " + ps_single_quote(narrow(g_app.wslExe));
        for (const std::string& a : cmd.args) {
            script += L" " + ps_single_quote(a);
        }
        std::wstring b64 = base64_of_utf16(script);
        std::wstring line = widen(term) + L" -NoExit -EncodedCommand " + b64;
        launched = launch_process_w(line, CREATE_NEW_CONSOLE);
    } else if (term == "cmd.exe") {
        std::wstring line = L"cmd.exe /K " + widen(cmd.to_string(narrow(g_app.wslExe)));
        launched = launch_process_w(line, CREATE_NEW_CONSOLE);
    }
    if (!launched) {
        std::wstring line = widen(cmd.to_string(narrow(g_app.wslExe)));
        launch_process_w(line, CREATE_NEW_CONSOLE);
    }
    set_status(trs("status.launching"));
    refresh_distros();
}

std::string validate_config_error_text(const std::string& code, const config::KeyDef* def)
{
    if (code == "invalid_choice" && def) {
        std::string options;
        for (const std::string& c : config::enum_choices(*def)) {
            if (!options.empty()) options += ", ";
            options += c;
        }
        return trf("err.invalid_choice", {options});
    }
    std::string key = "err." + code;
    if (i18n::has_key(key.c_str())) {
        return trs(key.c_str());
    }
    return trs("err.invalid_value");
}

void route_mouse_wheel(WPARAM wp, LPARAM lp)
{
    // WM_MOUSEWHEEL normally goes to the focus window; route it to the control under the cursor
    // so page scrolling and card lists work regardless of focus.
    POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
    HWND cur = WindowFromPoint(pt);
    for (int depth = 0; depth < 8 && cur; ++depth) {
        wchar_t cls[64] = {0};
        GetClassNameW(cur, cls, 63);
        if (wcscmp(cls, WC_LISTVIEWW) == 0 || wcscmp(cls, L"ComboBox") == 0 || wcscmp(cls, L"ComboBoxEx32") == 0 ||
            wcscmp(cls, L"FluentDistroList") == 0 || wcscmp(cls, fl::kHostClass) == 0) {
            SendMessageW(cur, WM_MOUSEWHEEL, wp, lp);
            return;
        }
        cur = GetParent(cur);
    }
    HWND host = g_app.hosts[g_app.currentPage];
    if (host) {
        RECT hr;
        GetWindowRect(host, &hr);
        if (PtInRect(&hr, pt)) SendMessageW(host, WM_MOUSEWHEEL, wp, lp);
    }
}

// ---------------------------------------------------------------------------
// Entry point

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
{
    g_app.inst = hInstance;
    fl::init(hInstance);
    g_app.windowBrush = fl::window_brush();

    // Command line arguments
    int argc = 0;
    LPWSTR* argvW = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::string> args;
    if (argvW) {
        for (int i = 0; i < argc; ++i) args.push_back(narrow(argvW[i]));
        LocalFree(argvW);
    }
    tray::StartupOptions startup = tray::parse_startup_args(args);

    // Paths
    wchar_t pathbuf[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, pathbuf, MAX_PATH);
    g_app.exePath = pathbuf;
    std::wstring exe = g_app.exePath;
    size_t slash = exe.find_last_of(L"\\/");
    g_app.exeDir = (slash == std::wstring::npos) ? L"." : exe.substr(0, slash);

    wchar_t sysdir[MAX_PATH] = {0};
    GetSystemDirectoryW(sysdir, MAX_PATH);
    g_app.wslExe = std::wstring(sysdir) + L"\\wsl.exe";

    wchar_t envbuf[4096] = {0};
    if (GetEnvironmentVariableW(L"USERPROFILE", envbuf, 4096) > 0) g_app.userHome = envbuf;
    std::wstring appdata;
    if (GetEnvironmentVariableW(L"APPDATA", envbuf, 4096) > 0) appdata = envbuf;
    if (!appdata.empty()) {
        g_app.appDataDir = appdata + L"\\WSL-GUI-Manager";
    } else {
        g_app.appDataDir = g_app.exeDir;
    }
    wchar_t tempbuf[MAX_PATH] = {0};
    if (GetTempPathW(MAX_PATH, tempbuf) > 0) g_app.tempDir = tempbuf;
    g_app.settingsPath = g_app.appDataDir + L"\\settings.ini";

    if (startup.quit) {
        HWND existing = nullptr;
        for (int i = 0; i < 20 && !existing; ++i) {
            existing = FindWindowW(kWindowClass, nullptr);
            if (!existing) Sleep(50);
        }
        if (existing) {
            PostMessageW(existing, static_cast<UINT>(tray::kQuitMessage), 0, 0);
        }
        fl::shutdown();
        return 0;
    }
    if (startup.show_help) {
        std::string usage = tray::startup_usage(narrow(g_app.exePath));
        MessageBoxW(nullptr, widen(usage).c_str(), L"WSL GUI Manager", MB_OK | MB_ICONINFORMATION);
        fl::shutdown();
        return 0;
    }
    if (startup.show_version) {
        MessageBoxW(nullptr, L"WSL GUI Manager " WSLGM_VERSION L" (Hikaproj, MIT License)", L"WSL GUI Manager", MB_OK | MB_ICONINFORMATION);
        fl::shutdown();
        return 0;
    }

    // Single instance
    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = nullptr;
        for (int i = 0; i < 40 && !existing; ++i) {
            existing = FindWindowW(kWindowClass, nullptr);
            if (!existing) Sleep(50);
        }
        if (existing && !startup.tray) {
            PostMessageW(existing, tray::kIdWindowRestoreMessage, 0, 0);
        }
        CloseHandle(mutex);
        fl::shutdown();
        return 0;
    }

    // Settings (migrate the v1.0.0 location %APPDATA%\WSLGuiManager\app_settings.ini once)
    app::AppSettings defaults;
    defaults.template_dir = narrow(g_app.userHome) + "\\WSLTemplates";
    defaults.install_dir = narrow(g_app.userHome) + "\\WSL";
    defaults.language = "";
    defaults.terminal = "wt.exe";
    defaults.minimize_to_tray = true;
    app::AppSettings loaded = defaults;
    bool existed = app::load_settings(narrow(g_app.settingsPath), &loaded);
    if (!existed && !appdata.empty()) {
        std::string legacy_path = narrow(appdata) + "\\WSLGuiManager\\app_settings.ini";
        if (app::load_settings(legacy_path, &loaded)) {
            app::AppSettings check = defaults;
            if (app::load_settings(legacy_path, &check)) {
                loaded = check;
            }
            existed = true;
            app::save_settings(narrow(g_app.settingsPath), loaded);
        }
    }
    if (!existed) {
        loaded.language = i18n::code(i18n::detect_from_langid(GetUserDefaultUILanguage()));
        app::save_settings(narrow(g_app.settingsPath), loaded);
    }
    if (loaded.language.empty()) {
        loaded.language = i18n::code(i18n::detect_from_langid(GetUserDefaultUILanguage()));
    }
    g_app.settings = loaded;
    g_app.lang = i18n::from_code(g_app.settings.language, i18n::Lang::Ja);

    // DPI, theme and fonts
    g_app.dpi = static_cast<int>(GetDpiForSystem());
    if (g_app.dpi <= 0) g_app.dpi = 96;
    fl::refresh_system_state();
    fl::set_theme_mode(wsltheme::parse_mode(g_app.settings.theme));
    fl::rebuild_fonts(g_app.dpi);
    sync_app_fonts();

    // Cursors and icons
    g_app.arrowCursor = LoadCursorW(nullptr, IDC_ARROW);
    int cxIcon = GetSystemMetrics(SM_CXICON);
    int cyIcon = GetSystemMetrics(SM_CYICON);
    int cxSm = GetSystemMetrics(SM_CXSMICON);
    int cySm = GetSystemMetrics(SM_CYSMICON);
    g_app.iconAppLarge = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, cxIcon, cyIcon, LR_DEFAULTCOLOR));
    g_app.iconAppSmall = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, cxSm, cySm, LR_DEFAULTCOLOR));
    g_app.iconTrayRunning = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_TRAY_RUNNING), IMAGE_ICON, cxSm, cySm, LR_DEFAULTCOLOR));
    g_app.iconTrayStopped = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_TRAY_STOPPED), IMAGE_ICON, cxSm, cySm, LR_DEFAULTCOLOR));
    if (!g_app.iconTrayRunning) g_app.iconTrayRunning = g_app.iconAppSmall;
    if (!g_app.iconTrayStopped) g_app.iconTrayStopped = g_app.iconAppSmall;

    // Page hooks
    g_page_hooks[PAGE_DASHBOARD].create = dashboard_create;
    g_page_hooks[PAGE_INSTALL].create = install_create;
    g_page_hooks[PAGE_TRANSFER].create = transfer_create;
    g_page_hooks[PAGE_TEMPLATES].create = templates_create;
    g_page_hooks[PAGE_MOUNT].create = mount_create;
    g_page_hooks[PAGE_CONFIG].create = config_create;
    g_page_hooks[PAGE_SYSTEM].create = system_create;
    g_page_hooks[PAGE_SETTINGS].create = settings_create;

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_WIN95_CLASSES};
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = main_wnd_proc;
    wc.hInstance = hInstance;
    wc.hIcon = g_app.iconAppLarge;
    wc.hIconSm = g_app.iconAppSmall;
    wc.hCursor = g_app.arrowCursor;
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kWindowClass;
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(0, kWindowClass, L"WSL GUI Manager", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, fl::scale_px(1180), fl::scale_px(760), nullptr, nullptr,
                                hInstance, nullptr);
    if (!hwnd) {
        if (mutex) CloseHandle(mutex);
        fl::shutdown();
        return 1;
    }

    tray_add_icon();
    g_app.balloonShown = false;

    bool startHidden = startup.tray || startup.minimized || g_app.settings.start_minimized;
    if (startHidden) {
        g_app.startedInTray = true;
        g_app.hiddenToTray = true;
        start_tray_timer();
        show_tray_balloon_once("msg.tray_minimized_body");
    } else {
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
    }

    // Initial data load
    refresh_distros();
    refresh_online();
    refresh_templates_list();

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_MOUSEWHEEL) {
            route_mouse_wheel(msg.wParam, msg.lParam);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (mutex) CloseHandle(mutex);
    fl::shutdown();
    return 0;
}
