// WSL GUI Manager - Win32 application entry point, frame window, tray and async runner
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

#include <algorithm>
#include <cstdio>
#include <cwchar>

App g_app;
PageHooks g_page_hooks[PAGE_COUNT];

namespace {

constexpr int IDC_TAB_BASE = 900; // 900..907 reserved for the eight tab buttons
constexpr int IDC_PREVIEW_LABEL = 920;
constexpr int IDC_PREVIEW = 921;
constexpr int IDC_COPY = 922;
constexpr int IDC_LOG_LABEL = 923;
constexpr int IDC_LOG = 924;
constexpr int IDC_STATUS = 925;
constexpr int IDC_SIDEBAR_TITLE = 926;
constexpr int IDC_SIDEBAR_SUB = 927;

const char* kTabKeys[PAGE_COUNT] = {
    "tab.dashboard", "tab.install", "tab.transfer", "tab.templates",
    "tab.mount", "tab.config", "tab.system", "tab.settings",
};

void show_main_window_impl(bool activate);
void hide_to_tray_impl();
void relocalize_all_impl();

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

HFONT create_font(const wchar_t* face, int pt, int weight)
{
    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(pt, g_app.dpi, 72);
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    wcsncpy(lf.lfFaceName, face, LF_FACESIZE - 1);
    return CreateFontIndirectW(&lf);
}

void update_tab_fonts()
{
    for (int i = 0; i < PAGE_COUNT; ++i) {
        HWND b = g_app.tabButtons[i];
        if (b) {
            SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(i == g_app.currentPage ? g_app.fontBold : g_app.font), TRUE);
        }
    }
}

BOOL CALLBACK enum_font_proc(HWND child, LPARAM)
{
    if (GetPropW(child, L"wslgm_mono")) {
        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.fontMono), TRUE);
    } else {
        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.font), TRUE);
    }
    return TRUE;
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
    case tray::TrayCommand::Exit:
        really_exit();
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// Frame layout and window lifecycle

void layout_frame()
{
    if (!g_app.hwnd) return;
    RECT rc{};
    GetClientRect(g_app.hwnd, &rc);
    int W = rc.right;
    int H = rc.bottom;
    int sidebarW = (W < S(980)) ? S(164) : S(190);
    int pad = S(8);
    int logH = S(148);

    MoveWindow(g_app.sidebarTitle, S(14), S(14), sidebarW - S(24), S(24), TRUE);
    MoveWindow(g_app.sidebarSubtitle, S(14), S(36), sidebarW - S(24), S(34), TRUE);
    int ty = S(72);
    int bh = S(32);
    for (int i = 0; i < PAGE_COUNT; ++i) {
        MoveWindow(g_app.tabButtons[i], S(8), ty, sidebarW - S(16), bh, TRUE);
        ty += bh + S(4);
    }
    MoveWindow(g_app.statusLabel, S(10), H - S(44), sidebarW - S(20), S(40), TRUE);

    int lx = sidebarW + pad;
    int lw = W - lx - pad;
    int ly = H - logH;
    MoveWindow(g_app.previewLabel, lx, ly + S(1), S(240), S(18), TRUE);
    MoveWindow(g_app.copyBtn, W - pad - S(128), ly, S(128), S(24), TRUE);
    MoveWindow(g_app.previewEdit, lx, ly + S(24), lw - S(136), S(24), TRUE);
    MoveWindow(g_app.logLabel, lx, ly + S(52), S(240), S(18), TRUE);
    MoveWindow(g_app.logEdit, lx, ly + S(70), lw, logH - S(74), TRUE);

    g_app.contentRect.left = sidebarW + pad;
    g_app.contentRect.top = S(8);
    g_app.contentRect.right = W - pad;
    g_app.contentRect.bottom = H - logH - S(6);
    if (g_app.contentRect.right < g_app.contentRect.left + S(100)) g_app.contentRect.right = g_app.contentRect.left + S(100);
    if (g_app.contentRect.bottom < g_app.contentRect.top + S(100)) g_app.contentRect.bottom = g_app.contentRect.top + S(100);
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
    if (g_page_hooks[g_app.currentPage].layout) {
        g_page_hooks[g_app.currentPage].layout(g_app.contentRect);
    }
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
    set_text(g_app.sidebarTitle, i18n::tr(g_app.lang, "app.title"));
    set_text(g_app.sidebarSubtitle, trs("app.subtitle"));
    for (int i = 0; i < PAGE_COUNT; ++i) {
        set_text(g_app.tabButtons[i], trs(kTabKeys[i]));
        if (g_page_hooks[i].relocalize) g_page_hooks[i].relocalize();
    }
    set_text(g_app.previewLabel, trs("lbl.command_preview"));
    set_text(g_app.logLabel, trs("lbl.output_log"));
    set_text(g_app.copyBtn, trs("btn.copy_command"));
    SetWindowTextW(g_app.hwnd, widen(trs("app.title")).c_str());
    update_tray_icon_and_tip();
    update_tab_fonts();
    layout_frame();
    if (g_page_hooks[g_app.currentPage].layout) {
        g_page_hooks[g_app.currentPage].layout(g_app.contentRect);
    }
}

void create_frame_controls(HWND hwnd)
{
    g_app.sidebarTitle = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd,
                                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SIDEBAR_TITLE)), g_app.inst, nullptr);
    g_app.sidebarSubtitle = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 10, 10, hwnd,
                                            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SIDEBAR_SUB)), g_app.inst, nullptr);
    for (int i = 0; i < PAGE_COUNT; ++i) {
        g_app.tabButtons[i] = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
                                              hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TAB_BASE + i)), g_app.inst, nullptr);
    }
    g_app.previewLabel = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd,
                                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PREVIEW_LABEL)), g_app.inst, nullptr);
    g_app.previewEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_READONLY | ES_AUTOHSCROLL, 0, 0, 10, 10, hwnd,
                                        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PREVIEW)), g_app.inst, nullptr);
    SetPropW(g_app.previewEdit, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
    g_app.copyBtn = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10, hwnd,
                                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COPY)), g_app.inst, nullptr);
    g_app.logLabel = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd,
                                     reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOG_LABEL)), g_app.inst, nullptr);
    g_app.logEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | ES_NOHIDESEL,
                                    0, 0, 10, 10, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOG)), g_app.inst, nullptr);
    SetPropW(g_app.logEdit, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
    g_app.statusLabel = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 10, 10, hwnd,
                                        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATUS)), g_app.inst, nullptr);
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
    if (task->on_done) {
        task->on_done(r);
    }
    delete task;
    delete ct;
}

LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        g_app.hwnd = hwnd;
        g_app.taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
        create_frame_controls(hwnd);
        for (int p = 0; p < PAGE_COUNT; ++p) {
            if (g_page_hooks[p].create) {
                g_building_page = p;
                g_page_hooks[p].create();
                g_building_page = -1;
            }
        }
        apply_fonts_all();
        SendMessageW(g_app.sidebarTitle, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.fontTitle), TRUE);
        SendMessageW(g_app.sidebarSubtitle, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.font), TRUE);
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
        if (g_page_hooks[g_app.currentPage].layout) {
            g_page_hooks[g_app.currentPage].layout(g_app.contentRect);
        }
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lp);
        mmi->ptMinTrackSize.x = S(900);
        mmi->ptMinTrackSize.y = S(600);
        return 0;
    }
    case WM_DPICHANGED: {
        UINT new_dpi = HIWORD(wp);
        if (new_dpi != 0) {
            g_app.dpi = static_cast<int>(new_dpi);
            HFONT oldFont = g_app.font;
            HFONT oldBold = g_app.fontBold;
            HFONT oldTitle = g_app.fontTitle;
            HFONT oldMono = g_app.fontMono;
            recreate_fonts();
            apply_fonts_all();
            SendMessageW(g_app.sidebarTitle, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.fontTitle), TRUE);
            SendMessageW(g_app.sidebarSubtitle, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.font), TRUE);
            update_tab_fonts();
            if (oldFont) DeleteObject(oldFont);
            if (oldBold) DeleteObject(oldBold);
            if (oldTitle) DeleteObject(oldTitle);
            if (oldMono) DeleteObject(oldMono);
            RECT* suggested = reinterpret_cast<RECT*>(lp);
            if (suggested) {
                SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                             suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            relocalize_all_impl();
            layout_frame();
            if (g_page_hooks[g_app.currentPage].layout) g_page_hooks[g_app.currentPage].layout(g_app.contentRect);
        }
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        int code = HIWORD(wp);
        HWND ctrl = reinterpret_cast<HWND>(lp);
        if (id >= IDC_TAB_BASE && id < IDC_TAB_BASE + PAGE_COUNT) {
            if (code == BN_CLICKED) switch_page(id - IDC_TAB_BASE);
            return 0;
        }
        if (id == IDC_COPY && code == BN_CLICKED) {
            set_clipboard_text(g_app.previewCommand);
            set_status(trs("status.copied"));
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
        int page = g_app.currentPage;
        if (hdr && g_page_hooks[page].notify && g_page_hooks[page].notify(hdr, &res)) {
            return res;
        }
        break;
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
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss", 0, KEY_READ, &lxss) != ERROR_SUCCESS) {
        return;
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
        if (RegQueryValueExW(sub, L"DistributionName", nullptr, &type, reinterpret_cast<BYTE*>(distroname), &cb) != ERROR_SUCCESS || type != REG_SZ) {
            RegCloseKey(sub);
            continue;
        }
        std::string name = narrow(distroname);
        std::wstring base_path_w;
        wchar_t pathbuf[2048] = {0};
        cb = sizeof(pathbuf);
        if (RegQueryValueExW(sub, L"BasePath", nullptr, &type, reinterpret_cast<BYTE*>(pathbuf), &cb) == ERROR_SUCCESS && type == REG_SZ) {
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

} // namespace

// ---------------------------------------------------------------------------
// Public wrappers (definitions live in the anonymous namespace above)

void show_main_window(bool activate) { show_main_window_impl(activate); }
void hide_to_tray() { hide_to_tray_impl(); }
void relocalize_all() { relocalize_all_impl(); }

// Shared helpers exposed through app.h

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
    set_text(g_app.statusLabel, text);
}

void log_append(const std::string& text)
{
    if (!g_app.logEdit) return;
    std::string t = text;
    while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
    if (t.empty()) return;
    // Prefix each line? keep raw output with CRLF conversion.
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

void register_page_control(HWND hwnd, int page)
{
    if (hwnd && page >= 0 && page < PAGE_COUNT) {
        g_app.pageControls[page].push_back(hwnd);
    }
}

void recreate_fonts()
{
    g_app.font = create_font(L"Segoe UI", 9, FW_NORMAL);
    g_app.fontBold = create_font(L"Segoe UI", 9, FW_SEMIBOLD);
    g_app.fontTitle = create_font(L"Segoe UI", 12, FW_BOLD);
    g_app.fontMono = create_font(L"Consolas", 9, FW_NORMAL);
}

void apply_fonts_all()
{
    if (g_app.hwnd) EnumChildWindows(g_app.hwnd, enum_font_proc, 0);
}

void switch_page(int page)
{
    if (page < 0 || page >= PAGE_COUNT) return;
    g_app.currentPage = page;
    for (int i = 0; i < PAGE_COUNT; ++i) {
        for (HWND h : g_app.pageControls[i]) {
            if (h) ShowWindow(h, i == page ? SW_SHOW : SW_HIDE);
        }
    }
    update_tab_fonts();
    if (g_page_hooks[page].layout) g_page_hooks[page].layout(g_app.contentRect);
    if (g_page_hooks[page].on_show) g_page_hooks[page].on_show();
}

void run_command_async(const std::string& command_line, const std::string& label, DoneCallback on_done, bool log_output)
{
    AsyncTask* task = new AsyncTask();
    task->command_line = command_line;
    task->label = label;
    task->log_output = log_output;
    task->on_done = std::move(on_done);
    if (log_output) {
        set_status(trf("status.running_cmd", {label.empty() ? command_line : label}));
        log_append("> " + (label.empty() ? command_line : label));
    }
    HANDLE h = CreateThread(nullptr, 0, worker_proc, task, 0, nullptr);
    if (h) {
        CloseHandle(h);
    } else {
        delete task;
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

// ---------------------------------------------------------------------------
// Entry point

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
{
    g_app.inst = hInstance;
    g_app.windowBrush = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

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
    if (GetEnvironmentVariableW(L"APPDATA", envbuf, 4096) > 0) {
        g_app.appDataDir = std::wstring(envbuf) + L"\\WSLGuiManager";
    } else {
        g_app.appDataDir = g_app.exeDir;
    }
    wchar_t tempbuf[MAX_PATH] = {0};
    if (GetTempPathW(MAX_PATH, tempbuf) > 0) g_app.tempDir = tempbuf;
    g_app.settingsPath = g_app.appDataDir + L"\\app_settings.ini";

    if (startup.show_help) {
        std::string usage = tray::startup_usage(narrow(g_app.exePath));
        MessageBoxW(nullptr, widen(usage).c_str(), L"WSL GUI Manager", MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    if (startup.show_version) {
        MessageBoxW(nullptr, L"WSL GUI Manager 1.0.0 (Hikaproj, MIT License)", L"WSL GUI Manager", MB_OK | MB_ICONINFORMATION);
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
        return 0;
    }

    // Settings
    app::AppSettings defaults;
    defaults.template_dir = narrow(g_app.userHome) + "\\WSLTemplates";
    defaults.install_dir = narrow(g_app.userHome) + "\\WSL";
    defaults.language = "";
    defaults.terminal = "wt.exe";
    defaults.minimize_to_tray = true;
    app::AppSettings loaded = defaults;
    bool existed = app::load_settings(narrow(g_app.settingsPath), &loaded);
    if (!existed) {
        loaded.language = i18n::code(i18n::detect_from_langid(GetUserDefaultUILanguage()));
        app::save_settings(narrow(g_app.settingsPath), loaded);
    }
    if (loaded.language.empty()) {
        loaded.language = i18n::code(i18n::detect_from_langid(GetUserDefaultUILanguage()));
    }
    g_app.settings = loaded;
    g_app.lang = i18n::from_code(g_app.settings.language, i18n::Lang::Ja);

    // DPI and fonts
    g_app.dpi = static_cast<int>(GetDpiForSystem());
    if (g_app.dpi <= 0) g_app.dpi = 96;
    recreate_fonts();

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
    wc.hbrBackground = g_app.windowBrush;
    wc.lpszClassName = kWindowClass;
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(0, kWindowClass, L"WSL GUI Manager", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, S(1180), S(760), nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) {
        if (mutex) CloseHandle(mutex);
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
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (mutex) CloseHandle(mutex);
    return 0;
}
