// WSL GUI Manager - System / maintenance / command runner page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

namespace {

enum {
    ID_S_STATUS = 1601,
    ID_S_VERSION = 1602,
    ID_S_HELP = 1603,
    ID_S_WEB = 1604,
    ID_S_PRE = 1605,
    ID_S_UPDATE = 1606,
    ID_S_DEFVER = 1607,
    ID_S_DEFVER_BTN = 1608,
    ID_S_SHUTDOWN = 1609,
    ID_S_SYSSHELL = 1610,
    ID_S_DEBUGSHELL = 1611,
    ID_S_IPDISTRO = 1612,
    ID_S_IP_BTN = 1613,
    ID_S_RUNNER_LABEL = 1614,
    ID_S_RUNNER_ARGS = 1615,
    ID_S_RUNNER_HINT = 1616,
    ID_S_RUNNER_BTN = 1617,
    ID_S_CLEARLOG = 1618,
    ID_S_UPDATE_LABEL = 1619,
    ID_S_DEFVER_LABEL = 1620,
    ID_S_IP_LABEL = 1621,
    ID_S_QUICK_TITLE = 1622,
};

HWND s_status = nullptr;
HWND s_version = nullptr;
HWND s_help = nullptr;
HWND s_web = nullptr;
HWND s_pre = nullptr;
HWND s_update = nullptr;
HWND s_defver = nullptr;
HWND s_defver_btn = nullptr;
HWND s_shutdown = nullptr;
HWND s_sysshell = nullptr;
HWND s_debugshell = nullptr;
HWND s_ipdistro = nullptr;
HWND s_ip_btn = nullptr;
HWND s_runner_label = nullptr;
HWND s_runner_args = nullptr;
HWND s_runner_hint = nullptr;
HWND s_runner_btn = nullptr;
HWND s_clearlog = nullptr;
HWND s_update_label = nullptr;
HWND s_defver_label = nullptr;
HWND s_ip_label = nullptr;
HWND s_quick_title = nullptr;

void populate_ip_distros()
{
    if (!s_ipdistro) return;
    std::string cur = combo_text(s_ipdistro);
    combo_reset(s_ipdistro);
    combo_add(s_ipdistro, "");
    for (const wsl::Distro& d : g_app.distros) combo_add(s_ipdistro, d.name);
    if (!cur.empty()) {
        combo_set(s_ipdistro, cur);
    } else {
        combo_set_index(s_ipdistro, 0);
    }
}

void relocalize()
{
    set_text(s_quick_title, trs("sys.quick_title"));
    set_text(s_status, trs("sys.status_btn"));
    set_text(s_version, trs("sys.version_btn"));
    set_text(s_help, trs("sys.help_btn"));
    set_text(s_update_label, trs("sys.update_title"));
    set_text(s_web, trs("sys.web_download"));
    set_text(s_pre, trs("sys.pre_release"));
    set_text(s_update, trs("sys.update_btn"));
    set_text(s_defver_label, trs("sys.default_version"));
    set_text(s_defver_btn, trs("sys.set_default_version_btn"));
    set_text(s_shutdown, trs("sys.shutdown_btn"));
    set_text(s_sysshell, trs("sys.system_shell_btn"));
    set_text(s_debugshell, trs("sys.debug_shell_btn"));
    set_text(s_ip_label, trs("sys.ip_distro_label"));
    set_text(s_ip_btn, trs("sys.ip_btn"));
    set_text(s_runner_label, trs("sys.runner_title"));
    set_text(s_runner_hint, trs("sys.runner_hint"));
    set_text(s_runner_btn, trs("sys.runner_btn"));
    set_text(s_clearlog, trs("btn.clear"));

    int cur = combo_selected(s_defver);
    combo_reset(s_defver);
    combo_add(s_defver, "2");
    combo_add(s_defver, "1");
    combo_set_index(s_defver, cur < 0 ? 0 : cur);
    combo_reset(s_ipdistro);
    populate_ip_distros();
    SendMessageW(s_runner_args, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"--list --verbose"));
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_SYSTEM];
    int x = area.left;
    int y = area.top;
    int W = area.right - area.left;
    int gap = fl::scale_px(12);
    int pad = fl::scale_px(14);
    int left_w = (W - gap) * 46 / 100;
    int rx = x + left_w + gap;
    int right_w = W - left_w - gap;

    // Card A: quick actions
    int a_h = fl::scale_px(190);
    fl::host_decor_card(host, x, y, left_w, a_h);
    MoveWindow(s_quick_title, x + pad, y + fl::scale_px(8), left_w - pad * 2, fl::scale_px(24), TRUE);
    std::vector<HWND> btns = {s_status, s_version, s_help, s_shutdown, s_sysshell, s_debugshell, s_clearlog};
    flow_buttons(g_app.hwnd, btns, x + pad, y + fl::scale_px(38), x + left_w - pad, fl::scale_px(30), fl::scale_px(8),
                 fl::scale_px(6));

    // Card B: WSL update
    int b_y = y + a_h + gap;
    int b_h = fl::scale_px(118);
    fl::host_decor_card(host, x, b_y, left_w, b_h);
    MoveWindow(s_update_label, x + pad, b_y + fl::scale_px(8), left_w - pad * 2, fl::scale_px(24), TRUE);
    int ty = b_y + fl::scale_px(40);
    MoveWindow(s_web, x + pad, ty, left_w / 2 - pad, fl::scale_px(26), TRUE);
    MoveWindow(s_pre, x + pad + left_w / 2 - pad, ty, left_w / 2 - pad, fl::scale_px(26), TRUE);
    MoveWindow(s_update, x + pad, ty + fl::scale_px(34), fl::scale_px(130), fl::scale_px(32), TRUE);

    // Card C: default version + host IP
    int c_y = b_y + b_h + gap;
    int c_h = fl::scale_px(108);
    fl::host_decor_card(host, x, c_y, left_w, c_h);
    int lw = fl::scale_px(112);
    int inner_left = left_w - pad * 2;
    int row = c_y + fl::scale_px(14);
    int dv_combo_w = fl::scale_px(64);
    MoveWindow(s_defver_label, x + pad, row + fl::scale_px(4), lw, fl::scale_px(20), TRUE);
    MoveWindow(s_defver, x + pad + lw, row, dv_combo_w, fl::scale_px(200), TRUE);
    int dv_btn_w = inner_left - lw - dv_combo_w - fl::scale_px(8);
    if (dv_btn_w < fl::scale_px(60)) dv_btn_w = fl::scale_px(60);
    MoveWindow(s_defver_btn, x + pad + lw + dv_combo_w + fl::scale_px(8), row + fl::scale_px(1), dv_btn_w, fl::scale_px(28), TRUE);
    row += fl::scale_px(46);
    MoveWindow(s_ip_label, x + pad, row + fl::scale_px(4), lw, fl::scale_px(20), TRUE);
    int ip_btn_w = fl::scale_px(96);
    int ip_combo_w = left_w - pad * 2 - lw - ip_btn_w - fl::scale_px(8);
    if (ip_combo_w < fl::scale_px(70)) ip_combo_w = fl::scale_px(70);
    MoveWindow(s_ipdistro, x + pad + lw, row, ip_combo_w, fl::scale_px(200), TRUE);
    MoveWindow(s_ip_btn, x + left_w - pad - ip_btn_w, row + fl::scale_px(1), ip_btn_w, fl::scale_px(28), TRUE);

    // Card D: custom runner (right column)
    int d_h = fl::scale_px(176);
    if (area.bottom - y > d_h && area.bottom - y < fl::scale_px(260)) d_h = area.bottom - y;
    fl::host_decor_card(host, rx, y, right_w, d_h);
    int rpad = pad;
    int rinner = right_w - rpad * 2;
    MoveWindow(s_runner_label, rx + rpad, y + fl::scale_px(8), rinner, fl::scale_px(24), TRUE);
    int run_btn_w = fl::scale_px(96);
    MoveWindow(s_runner_args, rx + rpad, y + fl::scale_px(40), rinner - run_btn_w - fl::scale_px(8), fl::scale_px(30), TRUE);
    MoveWindow(s_runner_btn, rx + right_w - rpad - run_btn_w, y + fl::scale_px(40), run_btn_w, fl::scale_px(30), TRUE);
    MoveWindow(s_runner_hint, rx + rpad, y + fl::scale_px(80), rinner, d_h - fl::scale_px(90), TRUE);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_S_RUNNER_ARGS && code == EN_CHANGE) {
        std::string args = text::trim(get_text(s_runner_args));
        set_preview(args.empty() ? std::string() : ("wsl.exe " + args));
        return true;
    }
    if (code == BN_CLICKED) {
        switch (id) {
        case ID_S_STATUS: {
            wsl::Command c = wsl::status();
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c, nullptr, true, false);
            return true;
        }
        case ID_S_VERSION: {
            wsl::Command c = wsl::version();
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c, nullptr, true, false);
            return true;
        }
        case ID_S_HELP: {
            wsl::Command c = wsl::help();
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c, nullptr, true, false);
            return true;
        }
        case ID_S_UPDATE: {
            wsl::UpdateOptions u;
            u.pre_release = is_checked(s_pre);
            u.web_download = is_checked(s_web);
            wsl::Command c = wsl::update(u);
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c, nullptr, true, false);
            return true;
        }
        case ID_S_DEFVER_BTN: {
            int idx = combo_selected(s_defver);
            int v = idx == 1 ? 1 : 2;
            wsl::Command c = wsl::set_default_version(v);
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c, nullptr, true, false);
            return true;
        }
        case ID_S_SHUTDOWN:
            if (!g_app.settings.confirm_destructive ||
                confirm_box(g_app.hwnd, trs("msg.confirm_shutdown"), trs("dlg.confirm_title"))) {
                wsl::Command c = wsl::shutdown();
                set_preview(c.to_string("wsl.exe"));
                run_wsl_async(c);
            }
            return true;
        case ID_S_SYSSHELL: {
            launch_cui("", g_app.settings.terminal, "", "", "", "", true);
            return true;
        }
        case ID_S_DEBUGSHELL: {
            wsl::Command c = wsl::debug_shell();
            set_preview(c.to_string("wsl.exe"));
            STARTUPINFOW si{};
            si.cb = sizeof(si);
            PROCESS_INFORMATION pi{};
            std::wstring wcmd = widen(c.to_string(narrow(g_app.wslExe)));
            if (CreateProcessW(nullptr, &wcmd[0], nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, nullptr, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
            return true;
        }
        case ID_S_IP_BTN: {
            std::string d = combo_text(s_ipdistro);
            wsl::Command c = wsl::hostname_ip(d);
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c, nullptr, true, false);
            return true;
        }
        case ID_S_RUNNER_BTN: {
            std::string args = text::trim(get_text(s_runner_args));
            if (args.empty()) {
                set_status(trs("err.need_command"));
                return true;
            }
            std::string display = "wsl.exe " + args;
            std::string exec = narrow(g_app.wslExe) + " " + args;
            set_preview(display);
            run_command_async(exec, display, nullptr, true);
            return true;
        }
        case ID_S_CLEARLOG:
            log_clear();
            return true;
        case ID_S_WEB:
        case ID_S_PRE:
            return true;
        default:
            break;
        }
    }
    if ((id == ID_S_WEB || id == ID_S_PRE) && code == BN_CLICKED) return true;
    return id >= ID_S_STATUS && id <= ID_S_IP_LABEL;
}

} // namespace

void system_create()
{
    HWND parent = g_app.hwnd;
    s_quick_title = make_section(parent, ID_S_QUICK_TITLE, "");
    s_status = make_button_style(parent, ID_S_STATUS, "", fl::BtnStyle::Secondary);
    s_version = make_button_style(parent, ID_S_VERSION, "", fl::BtnStyle::Secondary);
    s_help = make_button_style(parent, ID_S_HELP, "", fl::BtnStyle::Secondary);
    s_update_label = make_section(parent, ID_S_UPDATE_LABEL, "");
    s_web = make_check(parent, ID_S_WEB, "");
    s_pre = make_check(parent, ID_S_PRE, "");
    s_update = make_button_style(parent, ID_S_UPDATE, "", fl::BtnStyle::Primary);
    s_defver_label = make_static(parent, ID_S_DEFVER_LABEL, "");
    s_defver = make_combo(parent, ID_S_DEFVER, false);
    s_defver_btn = make_button_style(parent, ID_S_DEFVER_BTN, "", fl::BtnStyle::Secondary);
    s_shutdown = make_button_style(parent, ID_S_SHUTDOWN, "", fl::BtnStyle::Secondary);
    s_sysshell = make_button_style(parent, ID_S_SYSSHELL, "", fl::BtnStyle::Secondary);
    s_debugshell = make_button_style(parent, ID_S_DEBUGSHELL, "", fl::BtnStyle::Secondary);
    s_ip_label = make_static(parent, ID_S_IP_LABEL, "");
    s_ipdistro = make_combo(parent, ID_S_IPDISTRO, false);
    s_ip_btn = make_button_style(parent, ID_S_IP_BTN, "", fl::BtnStyle::Secondary);
    s_runner_label = make_section(parent, ID_S_RUNNER_LABEL, "");
    s_runner_args = make_edit(parent, ID_S_RUNNER_ARGS);
    s_runner_btn = make_button_style(parent, ID_S_RUNNER_BTN, "", fl::BtnStyle::Primary);
    s_runner_hint = make_caption(parent, ID_S_RUNNER_HINT, "");
    s_clearlog = make_button_style(parent, ID_S_CLEARLOG, "", fl::BtnStyle::Secondary);

    g_page_hooks[PAGE_SYSTEM].layout = layout;
    g_page_hooks[PAGE_SYSTEM].relocalize = relocalize;
    g_page_hooks[PAGE_SYSTEM].on_distros = populate_ip_distros;
    g_page_hooks[PAGE_SYSTEM].command = handle_command;

    relocalize();
}
