// WSL GUI Manager - Dashboard page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

#include <algorithm>

namespace {

enum {
    ID_D_SEARCH = 1001,
    ID_D_LIST = 1002,
    ID_D_REFRESH = 1003,
    ID_D_START = 1004,
    ID_D_STOP = 1005,
    ID_D_RESTART = 1006,
    ID_D_SHUTDOWN = 1007,
    ID_D_SETDEFAULT = 1008,
    ID_D_CUI = 1009,
    ID_D_EXPLORER = 1010,
    ID_D_MOVE = 1011,
    ID_D_DELETE = 1012,
    ID_D_SETVERSION = 1013,
    ID_D_SUMMARY = 1014,
};

HWND s_search = nullptr;
HWND s_list = nullptr;
HWND s_summary = nullptr;
HWND s_refresh = nullptr;
HWND s_start = nullptr;
HWND s_stop = nullptr;
HWND s_restart = nullptr;
HWND s_shutdown = nullptr;
HWND s_setdefault = nullptr;
HWND s_cui = nullptr;
HWND s_explorer = nullptr;
HWND s_move = nullptr;
HWND s_delete = nullptr;
HWND s_setversion = nullptr;
std::string s_filter;

std::string lower_copy(std::string s)
{
    return text::to_lower_ascii(std::move(s));
}

const wsl::Distro* selected_distro()
{
    if (!s_list) return nullptr;
    int row = lv_selected(s_list);
    if (row < 0) return nullptr;
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!SendMessageW(s_list, LVM_GETITEMW, 0, reinterpret_cast<LPARAM>(&item))) return nullptr;
    size_t idx = static_cast<size_t>(item.lParam);
    if (idx >= g_app.distros.size()) return nullptr;
    return &g_app.distros[idx];
}

void update_buttons()
{
    const wsl::Distro* d = selected_distro();
    bool has = d != nullptr;
    enable_ctrl(s_start, has && !d->running);
    enable_ctrl(s_stop, has && d->running);
    enable_ctrl(s_restart, has);
    enable_ctrl(s_shutdown, true);
    enable_ctrl(s_setdefault, has && !d->is_default);
    enable_ctrl(s_cui, has);
    enable_ctrl(s_explorer, has);
    enable_ctrl(s_move, has);
    enable_ctrl(s_delete, has);
    enable_ctrl(s_setversion, has);
    if (has) {
        wsl::RunOptions r;
        r.distribution = d->name;
        set_preview(wsl::run(r).to_string("wsl.exe"));
    }
}

void populate_list()
{
    if (!s_list) return;
    lv_clear(s_list);
    std::string q = lower_copy(text::trim(s_filter));
    int running = 0;
    for (const wsl::Distro& d : g_app.distros) {
        if (d.running) ++running;
    }
    for (size_t i = 0; i < g_app.distros.size(); ++i) {
        const wsl::Distro& d = g_app.distros[i];
        std::string state_label = d.running ? trs("dash.state.running") : trs("dash.state.stopped");
        std::string ver = d.version > 0 ? std::to_string(d.version) : std::string("-");
        std::string is_def = d.is_default ? trs("dash.yes") : trs("dash.no");
        std::string size = d.disk_size_bytes > 0 ? text::format_bytes(d.disk_size_bytes) : std::string("-");
        if (!q.empty()) {
            std::string hay = lower_copy(d.name + " " + d.state + " " + state_label + " " + ver + " " + is_def + " " +
                                         d.base_path + " " + size);
            if (hay.find(q) == std::string::npos) continue;
        }
        lv_add_row(s_list, {d.name, state_label, ver, is_def, d.base_path, size}, static_cast<LPARAM>(i));
    }
    set_text(s_summary, trf("dash.summary", {std::to_string(g_app.distros.size()), std::to_string(running)}));
    if (g_app.distros.empty()) {
        set_text(s_summary, trs("dash.empty"));
    }
    update_buttons();
}

void relocalize()
{
    set_text(s_refresh, trs("btn.refresh"));
    set_text(s_start, trs("dash.action.start"));
    set_text(s_stop, trs("dash.action.stop"));
    set_text(s_restart, trs("dash.action.restart"));
    set_text(s_shutdown, trs("dash.action.shutdown_all"));
    set_text(s_setdefault, trs("dash.action.set_default"));
    set_text(s_cui, trs("dash.action.open_cui"));
    set_text(s_explorer, trs("dash.action.explorer"));
    set_text(s_move, trs("dash.action.move"));
    set_text(s_delete, trs("dash.action.delete"));
    set_text(s_setversion, trs("dash.action.set_version"));
    SendMessageW(s_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("dash.search_hint")).c_str()));
    lv_set_columns(s_list, {
        {trs("dash.col.name"), 200},
        {trs("dash.col.state"), 90},
        {trs("dash.col.version"), 60},
        {trs("dash.col.default"), 70},
        {trs("dash.col.base_path"), 300},
        {trs("dash.col.disk_size"), 100},
    });
    populate_list();
}

void layout(const RECT& area)
{
    int x = area.left;
    int y = area.top;
    int w = area.right - area.left;
    int search_w = S(260);
    if (search_w > w - S(220)) search_w = w / 2;
    MoveWindow(s_search, x, y, search_w, S(24), TRUE);
    MoveWindow(s_summary, x + search_w + S(8), y + S(3), w - search_w - S(8), S(20), TRUE);
    std::vector<HWND> btns = {s_refresh, s_start, s_stop, s_restart, s_shutdown, s_setdefault,
                              s_cui, s_explorer, s_move, s_delete, s_setversion};
    int next_y = flow_buttons(g_app.hwnd, btns, x, y + S(32), x + w, S(28), S(6), S(6));
    int list_y = next_y + S(8);
    int list_h = area.bottom - list_y;
    if (list_h < S(80)) list_h = S(80);
    MoveWindow(s_list, x, list_y, w, list_h, TRUE);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_D_SEARCH && code == EN_CHANGE) {
        s_filter = get_text(s_search);
        populate_list();
        return true;
    }
    if (code != BN_CLICKED) return id >= ID_D_SEARCH && id <= ID_D_SUMMARY;
    const wsl::Distro* d = selected_distro();
    switch (id) {
    case ID_D_REFRESH:
        refresh_distros();
        refresh_online();
        return true;
    case ID_D_START:
        if (d) {
            wsl::RunOptions r;
            r.distribution = d->name;
            r.exec = true;
            r.command = {"true"};
            wsl::Command c = wsl::run(r);
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c);
        }
        return true;
    case ID_D_STOP:
        if (d) {
            wsl::Command c = wsl::terminate(d->name);
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c);
        }
        return true;
    case ID_D_RESTART:
        if (d) {
            std::string name = d->name;
            run_wsl_async(wsl::terminate(name), [name](const proc::ProcessResult&) {
                wsl::RunOptions r;
                r.distribution = name;
                r.exec = true;
                r.command = {"true"};
                run_wsl_async(wsl::run(r));
            }, true, false);
        }
        return true;
    case ID_D_SHUTDOWN:
        if (!g_app.settings.confirm_destructive ||
            confirm_box(g_app.hwnd, trs("msg.confirm_shutdown"), trs("dlg.confirm_title"))) {
            wsl::Command c = wsl::shutdown();
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c);
        }
        return true;
    case ID_D_SETDEFAULT:
        if (d) {
            wsl::Command c = wsl::set_default(d->name);
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c);
        }
        return true;
    case ID_D_CUI:
        if (d) open_cui_dialog(d->name);
        return true;
    case ID_D_EXPLORER:
        if (d) open_wsl_explorer(d->name);
        return true;
    case ID_D_MOVE:
        if (d) {
            std::string name = d->name;
            std::string dest;
            if (browse_folder(g_app.hwnd, trs("transfer.browse_folder"), &dest) && !dest.empty()) {
                if (!g_app.settings.confirm_destructive ||
                    confirm_box(g_app.hwnd, trf("transfer.move_confirm_msg", {name, dest}), trs("transfer.move_confirm_title"))) {
                    wsl::Command c = wsl::manage_move(name, dest);
                    set_preview(c.to_string("wsl.exe"));
                    run_wsl_async(c, [](const proc::ProcessResult& r) {
                        if (!r.started || r.exit_code != 0) {
                            log_append(trs("dash.move_fallback_hint"));
                        }
                    });
                }
            }
        }
        return true;
    case ID_D_DELETE:
        if (d) {
            std::string name = d->name;
            if (!g_app.settings.confirm_destructive ||
                confirm_box(g_app.hwnd, trf("msg.confirm_unregister", {name}), trs("dlg.confirm_title"))) {
                wsl::Command c = wsl::unregister(name);
                set_preview(c.to_string("wsl.exe"));
                run_wsl_async(c);
            }
        }
        return true;
    case ID_D_SETVERSION:
        if (d) {
            std::string name = d->name;
            std::string val = "2";
            if (prompt_input(g_app.hwnd, trs("dash.version_prompt_title"), trs("dash.version_prompt_label"), &val)) {
                std::string t = text::trim(val);
                if (t != "1" && t != "2") {
                    set_status(trf("status.invalid_value", {trs("dash.version_prompt_label")}));
                } else {
                    wsl::Command c = wsl::set_version(name, t == "1" ? 1 : 2);
                    set_preview(c.to_string("wsl.exe"));
                    run_wsl_async(c);
                }
            }
        }
        return true;
    default:
        break;
    }
    return id >= ID_D_SEARCH && id <= ID_D_SUMMARY;
}

bool handle_notify(NMHDR* hdr, LRESULT* result)
{
    if (!hdr || hdr->idFrom != ID_D_LIST) return false;
    if (hdr->code == LVN_ITEMCHANGED) {
        update_buttons();
        return true;
    }
    if (hdr->code == NM_DBLCLK) {
        const wsl::Distro* d = selected_distro();
        if (d) open_cui_dialog(d->name);
        if (result) *result = 0;
        return true;
    }
    return false;
}

} // namespace

void dashboard_create()
{
    HWND parent = g_app.hwnd;
    s_search = make_edit(parent, ID_D_SEARCH);
    s_summary = make_static(parent, ID_D_SUMMARY, "");
    s_refresh = make_button(parent, ID_D_REFRESH, "");
    s_start = make_button(parent, ID_D_START, "");
    s_stop = make_button(parent, ID_D_STOP, "");
    s_restart = make_button(parent, ID_D_RESTART, "");
    s_shutdown = make_button(parent, ID_D_SHUTDOWN, "");
    s_setdefault = make_button(parent, ID_D_SETDEFAULT, "");
    s_cui = make_button(parent, ID_D_CUI, "");
    s_explorer = make_button(parent, ID_D_EXPLORER, "");
    s_move = make_button(parent, ID_D_MOVE, "");
    s_delete = make_button(parent, ID_D_DELETE, "");
    s_setversion = make_button(parent, ID_D_SETVERSION, "");
    s_list = make_list(parent, ID_D_LIST);

    g_page_hooks[PAGE_DASHBOARD].layout = layout;
    g_page_hooks[PAGE_DASHBOARD].relocalize = relocalize;
    g_page_hooks[PAGE_DASHBOARD].on_distros = populate_list;
    g_page_hooks[PAGE_DASHBOARD].command = handle_command;
    g_page_hooks[PAGE_DASHBOARD].notify = handle_notify;

    relocalize();
}
