// WSL GUI Manager - CUI launch dialog (standard Win32 controls, metric layout)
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
    HWND labels[7]{};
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
const char* kLabelKeys[7] = {"cui.distro", "cui.terminal", "cui.user", "cui.cwd", "cui.shell_type",
                             "cui.exec_command", "cui.preview"};

HWND make_dlg_ctrl(HWND parent, const wchar_t* cls, const std::string& text, DWORD style, int id)
{
    HWND c = CreateWindowExW(0, cls, widen(text).c_str(), style, 0, 0, 10, 10, parent,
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

int cui_client_height()
{
    int pad = S(16);
    int field_h = ui_field_h();
    int row_h = field_h + S(8);
    int body_line = fl::line_height_kind(fl::FK_BODY);
    int sys_h = body_line * 2 + S(14);
    int cap_h = fl::line_height_kind(fl::FK_CAPTION);
    int mono_h = fl::line_height_kind(fl::FK_MONO_SMALL) * 3 + S(18);
    if (mono_h < S(68)) mono_h = S(68);
    int btn_h = ui_button_h();
    return pad + 6 * row_h + sys_h + S(8) + cap_h + S(4) + mono_h + S(12) + btn_h + pad;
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

        for (int i = 0; i < 7; ++i) {
            st->labels[i] = make_dlg_ctrl(hwnd, L"STATIC", trs(kLabelKeys[i]), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 0);
        }
        st->distro = make_dlg_ctrl(hwnd, L"COMBOBOX", "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, IDC_CUI_DISTRO);
        for (const wsl::Distro& d : g_app.distros) combo_add(st->distro, d.name);
        set_text(st->distro, st->initial_distro);

        st->terminal = make_dlg_ctrl(hwnd, L"COMBOBOX", "",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, IDC_CUI_TERMINAL);
        for (int i = 0; i < 5; ++i) combo_add(st->terminal, trs(kTerminalKeys[i]));
        int tidx = 0;
        for (int i = 0; i < 5; ++i) {
            if (g_app.settings.terminal == kTerminalIds[i]) tidx = i;
        }
        combo_set_index(st->terminal, tidx);

        st->user = make_dlg_ctrl(hwnd, L"EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER, IDC_CUI_USER);
        st->cwd = make_dlg_ctrl(hwnd, L"EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER, IDC_CUI_CWD);
        st->shell = make_dlg_ctrl(hwnd, L"COMBOBOX", "",
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, IDC_CUI_SHELL);
        for (int i = 0; i < 5; ++i) combo_add(st->shell, trs(kShellKeys[i]));
        combo_set_index(st->shell, 0);
        st->exec = make_dlg_ctrl(hwnd, L"EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER, IDC_CUI_EXEC);
        st->system = make_dlg_ctrl(hwnd, fl::kToggleClass, trs("cui.system"),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_MULTILINE, IDC_CUI_SYSTEM);

        st->preview = make_dlg_ctrl(hwnd, L"EDIT", "",
                                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL | WS_BORDER,
                                    IDC_CUI_PREVIEW);
        if (st->preview) {
            SetPropW(st->preview, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
            SetPropW(st->preview, L"fl_log", reinterpret_cast<HANDLE>(1));
            fl::set_font_kind(st->preview, fl::FK_MONO_SMALL);
        }

        st->launch = make_dlg_ctrl(hwnd, fl::kButtonClass, trs("cui.launch"),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, IDC_CUI_LAUNCH);
        st->cancel = make_dlg_ctrl(hwnd, fl::kButtonClass, trs("btn.cancel"),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, IDC_CUI_CANCEL);
        if (st->launch) fl::set_button_style(st->launch, fl::BtnStyle::Primary);

        // Metric-based layout
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int pad = S(16);
        int field_h = ui_field_h();
        int row_h = field_h + S(8);
        int body_line = fl::line_height_kind(fl::FK_BODY);
        int cap_h = fl::line_height_kind(fl::FK_CAPTION) + S(2);
        int label_w = S(120);
        {
            HDC dc = GetDC(hwnd);
            if (dc) {
                for (int i = 0; i < 6; ++i) {
                    std::wstring t = widen(trs(kLabelKeys[i]));
                    int tw = fl::text_width(dc, t, fl::fonts().body) + S(14);
                    if (tw > label_w) label_w = tw;
                }
                ReleaseDC(hwnd, dc);
            }
        }
        if (label_w > rc.right - pad * 2 - S(220)) label_w = rc.right - pad * 2 - S(220);
        if (label_w < S(90)) label_w = S(90);
        int field_x = pad + label_w;
        int field_w = rc.right - pad - field_x;
        if (field_w < S(120)) field_w = S(120);

        int y = pad;
        HWND fields[6] = {st->distro, st->terminal, st->user, st->cwd, st->shell, st->exec};
        for (int i = 0; i < 6; ++i) {
            int lh = fl::line_height_kind(fl::FK_BODY);
            int ly = y + (field_h - lh) / 2;
            MoveWindow(st->labels[i], pad, ly, label_w - S(8), lh, TRUE);
            MoveWindow(fields[i], field_x, y, field_w, (i == 0 || i == 1 || i == 4) ? S(200) : field_h, TRUE);
            y += row_h;
        }
        int sys_w = rc.right - pad * 2;
        int sys_h = checkbox_h(st->system, sys_w);
        MoveWindow(st->system, pad, y, sys_w, sys_h, TRUE);
        y += (sys_h > body_line * 2 + S(14) ? sys_h : body_line * 2 + S(14)) + S(8);

        MoveWindow(st->labels[6], pad, y, rc.right - pad * 2, cap_h, TRUE);
        y += cap_h + S(4);
        int btn_h = ui_button_h();
        int bottom_btn_y = rc.bottom - pad - btn_h;
        int mono_h = bottom_btn_y - S(12) - y;
        if (mono_h < S(56)) mono_h = S(56);
        MoveWindow(st->preview, pad, y, rc.right - pad * 2, mono_h, TRUE);

        int launch_w = S(88), cancel_w = S(88);
        {
            HDC dc = GetDC(hwnd);
            if (dc) {
                int tw1 = fl::text_width(dc, widen(trs("cui.launch")), fl::fonts().body) + S(32);
                int tw2 = fl::text_width(dc, widen(trs("btn.cancel")), fl::fonts().body) + S(32);
                if (tw1 > launch_w) launch_w = tw1;
                if (tw2 > cancel_w) cancel_w = tw2;
                ReleaseDC(hwnd, dc);
            }
        }
        MoveWindow(st->launch, rc.right - pad - cancel_w - launch_w - S(8), bottom_btn_y, launch_w, btn_h, TRUE);
        MoveWindow(st->cancel, rc.right - pad - cancel_w, bottom_btn_y, cancel_w, btn_h, TRUE);

        fl::apply_theme_recursive(hwnd);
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
            if (code == BN_CLICKED || code == CBN_SELCHANGE) update_cui_preview(st);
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
    default:
        break;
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
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    RECT adj{0, 0, S(640), cui_client_height()};
    AdjustWindowRectEx(&adj, style, FALSE, WS_EX_DLGMODALFRAME);
    int wpx = adj.right - adj.left;
    int hpx = adj.bottom - adj.top;
    RECT prc{};
    if (g_app.hwnd) GetWindowRect(g_app.hwnd, &prc);
    int x = g_app.hwnd ? prc.left + ((prc.right - prc.left) - wpx) / 2 : CW_USEDEFAULT;
    int y = g_app.hwnd ? prc.top + ((prc.bottom - prc.top) - hpx) / 2 : CW_USEDEFAULT;
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, cls, widen(trs("cui.title")).c_str(), style, x, y, wpx, hpx,
                                g_app.hwnd, nullptr, g_app.inst, &st);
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
