// WSL GUI Manager - CUI launch dialog
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

namespace {

enum {
    IDC_CUI_DISTRO = 2101,
    IDC_CUI_TERMINAL = 2102,
    IDC_CUI_USER = 2103,
    IDC_CUI_CWD = 2104,
    IDC_CUI_SHELL = 2105,
    IDC_CUI_EXEC = 2106,
    IDC_CUI_SYSTEM = 2107,
    IDC_CUI_PREVIEW = 2108,
    IDC_CUI_LAUNCH = 2109,
    IDC_CUI_CANCEL = 2110,
};

struct CuiState {
    HWND hwnd = nullptr;
    HWND distro = nullptr;
    HWND terminal = nullptr;
    HWND user = nullptr;
    HWND cwd = nullptr;
    HWND shell = nullptr;
    HWND exec = nullptr;
    HWND system = nullptr;
    HWND preview = nullptr;
    HWND launch = nullptr;
    HWND cancel = nullptr;
    HWND labels[8]{};
    std::string initial_distro;
    bool launch_requested = false;
    bool done = false;
};

const char* kTerminalKeys[5] = {"cui.terminal.wt", "cui.terminal.pwsh", "cui.terminal.powershell",
                                "cui.terminal.cmd", "cui.terminal.console"};
const char* kTerminalIds[5] = {"wt.exe", "pwsh.exe", "powershell.exe", "cmd.exe", "console"};
const char* kShellKeys[5] = {"cui.shell.default", "cui.shell.standard", "cui.shell.login", "cui.shell.nologin",
                             "cui.shell.none"};
const char* kShellIds[5] = {"", "standard", "login", "nologin", "none"};

HWND make_dlg_ctrl(HWND parent, const wchar_t* cls, const std::string& text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, widen(text).c_str(), style, S(x), S(y), S(w), S(h), parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_app.inst, nullptr);
    if (c) fl::set_font_kind(c, fl::FK_BODY);
    return c;
}

std::string combo_text_raw(HWND combo)
{
    int len = GetWindowTextLengthW(combo);
    if (len <= 0) {
        int idx = combo_selected(combo);
        if (idx < 0) return std::string();
        len = static_cast<int>(SendMessageW(combo, CB_GETLBTEXTLEN, static_cast<WPARAM>(idx), 0));
        if (len <= 0) return std::string();
        std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
        SendMessageW(combo, CB_GETLBTEXT, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&buf[0]));
        return narrow(buf.c_str());
    }
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(combo, &buf[0], len + 1);
    return narrow(buf.c_str());
}

void update_cui_preview(CuiState* st)
{
    if (!st || !st->hwnd) return;
    std::string distro = combo_text_raw(st->distro);
    int tidx = combo_selected(st->terminal);
    std::string term_id = (tidx >= 0 && tidx < 5) ? kTerminalIds[tidx] : "wt.exe";
    int sidx = combo_selected(st->shell);
    std::string shell_id = (sidx >= 0 && sidx < 5) ? kShellIds[sidx] : "";
    bool sys = is_checked(st->system);
    std::string prev = build_cui_command_preview(distro, term_id, get_text(st->user), get_text(st->cwd), shell_id,
                                                 get_text(st->exec), sys);
    set_text(st->preview, prev);
}

void do_launch(CuiState* st)
{
    if (!st) return;
    std::string distro = combo_text_raw(st->distro);
    int tidx = combo_selected(st->terminal);
    std::string term_id = (tidx >= 0 && tidx < 5) ? kTerminalIds[tidx] : "wt.exe";
    int sidx = combo_selected(st->shell);
    std::string shell_id = (sidx >= 0 && sidx < 5) ? kShellIds[sidx] : "";
    bool sys = is_checked(st->system);
    if (!sys && distro.empty()) {
        set_status(trs("err.need_distro"));
        return;
    }
    st->launch_requested = true;
    st->done = true;
    launch_cui(distro, term_id, get_text(st->user), get_text(st->cwd), shell_id, get_text(st->exec), sys);
    DestroyWindow(st->hwnd);
}

LRESULT CALLBACK cui_dlg_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    CuiState* st = reinterpret_cast<CuiState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        st = reinterpret_cast<CuiState*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        st->hwnd = hwnd;
        fl::apply_window_chrome(hwnd);

        const char* label_keys[7] = {"cui.distro", "cui.terminal", "cui.user", "cui.cwd", "cui.shell_type",
                                     "cui.exec_command", "cui.preview"};
        int ys[7] = {18, 50, 82, 114, 146, 178, 242};
        for (int i = 0; i < 7; ++i) {
            st->labels[i] = make_dlg_ctrl(hwnd, L"STATIC", trs(label_keys[i]),
                                          WS_CHILD | WS_VISIBLE, 16, ys[i] + 3, 175, 20, 0);
        }

        st->distro = make_dlg_ctrl(hwnd, L"COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL,
                                   195, 18, 345, 220, IDC_CUI_DISTRO);
        for (const wsl::Distro& d : g_app.distros) combo_add(st->distro, d.name);
        set_text(st->distro, st->initial_distro);

        st->terminal = make_dlg_ctrl(hwnd, L"COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                     195, 50, 345, 200, IDC_CUI_TERMINAL);
        for (int i = 0; i < 5; ++i) combo_add(st->terminal, trs(kTerminalKeys[i]));
        int tidx = 0;
        for (int i = 0; i < 5; ++i) {
            if (g_app.settings.terminal == kTerminalIds[i]) tidx = i;
        }
        combo_set_index(st->terminal, tidx);

        st->user = make_dlg_ctrl(hwnd, L"EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 195, 82, 345, 24, IDC_CUI_USER);
        st->cwd = make_dlg_ctrl(hwnd, L"EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                195, 114, 345, 24, IDC_CUI_CWD);
        st->shell = make_dlg_ctrl(hwnd, L"COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                  195, 146, 345, 200, IDC_CUI_SHELL);
        for (int i = 0; i < 5; ++i) combo_add(st->shell, trs(kShellKeys[i]));
        combo_set_index(st->shell, 0);
        st->exec = make_dlg_ctrl(hwnd, L"EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 195, 178, 345, 24, IDC_CUI_EXEC);
        st->system = make_dlg_ctrl(hwnd, fl::kToggleClass, trs("cui.system"),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP, 195, 208, 345, 26, IDC_CUI_SYSTEM);

        st->preview = make_dlg_ctrl(hwnd, L"EDIT", "",
                                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL | WS_BORDER,
                                    16, 264, 524, 68, IDC_CUI_PREVIEW);
        if (st->preview) {
            SetPropW(st->preview, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
            SetPropW(st->preview, L"fl_log", reinterpret_cast<HANDLE>(1));
            fl::set_font_kind(st->preview, fl::FK_MONO_SMALL);
        }

        st->launch = make_dlg_ctrl(hwnd, fl::kButtonClass, trs("cui.launch"),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP, 290, 346, 120, 32, IDC_CUI_LAUNCH);
        st->cancel = make_dlg_ctrl(hwnd, fl::kButtonClass, trs("btn.cancel"),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP, 420, 346, 120, 32, IDC_CUI_CANCEL);
        if (st->launch) fl::set_button_style(st->launch, fl::BtnStyle::Primary);
        update_cui_preview(st);
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wp), &rc, fl::window_brush());
        return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return reinterpret_cast<LRESULT>(fl::ctl_color(reinterpret_cast<HDC>(wp), reinterpret_cast<HWND>(lp), msg));
    case WM_COMMAND: {
        int id = LOWORD(wp);
        int code = HIWORD(wp);
        if (id == IDC_CUI_LAUNCH && code == BN_CLICKED) {
            do_launch(st);
            return 0;
        }
        if (id == IDC_CUI_CANCEL && code == BN_CLICKED) {
            if (st) st->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        if (id == IDC_CUI_SYSTEM || id == IDC_CUI_TERMINAL || id == IDC_CUI_SHELL) {
            update_cui_preview(st);
        } else if (id == IDC_CUI_DISTRO || id == IDC_CUI_USER || id == IDC_CUI_CWD || id == IDC_CUI_EXEC) {
            if (code == EN_CHANGE || code == CBN_EDITCHANGE || code == CBN_SELCHANGE) {
                update_cui_preview(st);
            }
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            if (st) st->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        if (st) st->done = true;
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

void open_cui_dialog(const std::string& initial_distro)
{
    static bool registered = false;
    const wchar_t* cls = L"WSLGuiCuiDialog";
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = cui_dlg_proc;
        wc.hInstance = g_app.inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        wc.lpszClassName = cls;
        RegisterClassExW(&wc);
        registered = true;
    }
    CuiState st;
    st.initial_distro = initial_distro;
    int wpx = S(600);
    int hpx = S(452);
    RECT prc{};
    if (g_app.hwnd) GetWindowRect(g_app.hwnd, &prc);
    int x = g_app.hwnd ? prc.left + ((prc.right - prc.left) - wpx) / 2 : CW_USEDEFAULT;
    int y = g_app.hwnd ? prc.top + ((prc.bottom - prc.top) - hpx) / 2 : CW_USEDEFAULT;
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, cls, widen(trs("cui.title")).c_str(),
                                WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, wpx, hpx, g_app.hwnd, nullptr, g_app.inst, &st);
    if (!hwnd) return;
    EnableWindow(g_app.hwnd, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    MSG msg{};
    while (IsWindow(hwnd) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && (msg.wParam == VK_RETURN || msg.wParam == VK_ESCAPE)) {
            SendMessageW(hwnd, WM_COMMAND,
                         MAKEWPARAM(msg.wParam == VK_RETURN ? IDC_CUI_LAUNCH : IDC_CUI_CANCEL, BN_CLICKED), 0);
            continue;
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(g_app.hwnd, TRUE);
    if (g_app.hwnd && !g_app.hiddenToTray) SetForegroundWindow(g_app.hwnd);
}
