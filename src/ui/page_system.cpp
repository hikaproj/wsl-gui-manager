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
    int x = area.left;
    int y = area.top;
    int w = area.right - area.left;

    std::vector<HWND> btns = {s_status, s_version, s_help, s_shutdown, s_sysshell, s_debugshell, s_clearlog};
    y = flow_buttons(g_app.hwnd, btns, x, y, area.right, S(28), S(6), S(6));
    y += S(10);

    MoveWindow(s_update_label, x, y, S(170), S(20), TRUE);
    MoveWindow(s_web, x + S(174), y, S(300), S(24), TRUE);
    y += S(28);
    MoveWindow(s_pre, x + S(174), y, S(300), S(24), TRUE);
    MoveWindow(s_update, x + w - S(130), y, S(130), S(26), TRUE);
    y += S(36);

    MoveWindow(s_defver_label, x, y + S(4), S(170), S(20), TRUE);
    MoveWindow(s_defver, x + S(174), y, S(80), S(160), TRUE);
    MoveWindow(s_defver_btn, x + S(262), y, S(170), S(26), TRUE);
    y += S(36);

    MoveWindow(s_ip_label, x, y + S(4), S(170), S(20), TRUE);
    MoveWindow(s_ipdistro, x + S(174), y, S(190), S(200), TRUE);
    MoveWindow(s_ip_btn, x + S(372), y, S(150), S(26), TRUE);
    y += S(40);

    MoveWindow(s_runner_label, x, y, S(260), S(20), TRUE);
    y += S(24);
    MoveWindow(s_runner_args, x, y, w - S(130), S(26), TRUE);
    MoveWindow(s_runner_btn, x + w - S(124), y, S(124), S(26), TRUE);
    y += S(32);
    MoveWindow(s_runner_hint, x, y, w, S(40), TRUE);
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
    s_status = make_button(parent, ID_S_STATUS, "");
    s_version = make_button(parent, ID_S_VERSION, "");
    s_help = make_button(parent, ID_S_HELP, "");
    s_update_label = make_static(parent, ID_S_UPDATE_LABEL, "");
    s_web = make_check(parent, ID_S_WEB, "");
    s_pre = make_check(parent, ID_S_PRE, "");
    s_update = make_button(parent, ID_S_UPDATE, "");
    s_defver_label = make_static(parent, ID_S_DEFVER_LABEL, "");
    s_defver = make_combo(parent, ID_S_DEFVER, false);
    s_defver_btn = make_button(parent, ID_S_DEFVER_BTN, "");
    s_shutdown = make_button(parent, ID_S_SHUTDOWN, "");
    s_sysshell = make_button(parent, ID_S_SYSSHELL, "");
    s_debugshell = make_button(parent, ID_S_DEBUGSHELL, "");
    s_ip_label = make_static(parent, ID_S_IP_LABEL, "");
    s_ipdistro = make_combo(parent, ID_S_IPDISTRO, false);
    s_ip_btn = make_button(parent, ID_S_IP_BTN, "");
    s_runner_label = make_static(parent, ID_S_RUNNER_LABEL, "");
    s_runner_args = make_edit(parent, ID_S_RUNNER_ARGS);
    s_runner_btn = make_button(parent, ID_S_RUNNER_BTN, "");
    s_runner_hint = make_static(parent, ID_S_RUNNER_HINT, "");
    s_clearlog = make_button(parent, ID_S_CLEARLOG, "");

    g_page_hooks[PAGE_SYSTEM].layout = layout;
    g_page_hooks[PAGE_SYSTEM].relocalize = relocalize;
    g_page_hooks[PAGE_SYSTEM].on_distros = populate_ip_distros;
    g_page_hooks[PAGE_SYSTEM].command = handle_command;

    relocalize();
}
