// WSL GUI Manager - Dashboard page (standard ListView + action bar, KPI cards)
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
    ID_D_TERMINAL = 1009,
    ID_D_EXPLORER = 1010,
    ID_D_MOVE = 1011,
    ID_D_DELETE = 1012,
    ID_D_SETVERSION = 1013,
    ID_D_SUMMARY = 1014,
    ID_D_NEW = 1015,
    ID_D_KPI_VAL_BASE = 1020,
    ID_D_KPI_LBL_BASE = 1030,
};

HWND s_search = nullptr;
HWND s_list = nullptr;
HWND s_summary = nullptr;
HWND s_refresh = nullptr;
HWND s_new = nullptr;
HWND s_shutdown = nullptr;
HWND s_start = nullptr;
HWND s_stop = nullptr;
HWND s_restart = nullptr;
HWND s_setdefault = nullptr;
HWND s_terminal = nullptr;
HWND s_explorer = nullptr;
HWND s_move = nullptr;
HWND s_version = nullptr;
HWND s_delete = nullptr;
HWND s_kpi_val[4]{};
HWND s_kpi_lbl[4]{};
std::string s_filter;

int selected_index_in_app()
{
    if (!s_list) return -1;
    int row = lv_selected(s_list);
    if (row < 0) return -1;
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!SendMessageW(s_list, LVM_GETITEMW, 0, reinterpret_cast<LPARAM>(&item))) return -1;
    int idx = static_cast<int>(item.lParam);
    if (idx < 0 || idx >= static_cast<int>(g_app.distros.size())) return -1;
    return idx;
}

const wsl::Distro* selected_distro()
{
    int idx = selected_index_in_app();
    if (idx < 0) return nullptr;
    return &g_app.distros[static_cast<size_t>(idx)];
}

void dash_do_start(const std::string& name)
{
    wsl::RunOptions r;
    r.distribution = name;
    r.exec = true;
    r.command = {"true"};
    wsl::Command c = wsl::run(r);
    set_preview(c.to_string("wsl.exe"));
    run_wsl_async(c);
}

void dash_do_stop(const std::string& name)
{
    wsl::Command c = wsl::terminate(name);
    set_preview(c.to_string("wsl.exe"));
    run_wsl_async(c);
}

void dash_do_restart(const std::string& name)
{
    run_wsl_async(wsl::terminate(name), [name](const proc::ProcessResult&) {
        wsl::RunOptions r;
        r.distribution = name;
        r.exec = true;
        r.command = {"true"};
        run_wsl_async(wsl::run(r));
    }, true, false);
}

void dash_do_set_default(const std::string& name)
{
    wsl::Command c = wsl::set_default(name);
    set_preview(c.to_string("wsl.exe"));
    run_wsl_async(c);
}

void dash_do_delete(const std::string& name)
{
    if (!g_app.settings.confirm_destructive ||
        confirm_box(g_app.hwnd, trf("msg.confirm_unregister", {name}), trs("dlg.confirm_title"))) {
        wsl::Command c = wsl::unregister(name);
        set_preview(c.to_string("wsl.exe"));
        run_wsl_async(c);
    }
}

void dash_do_move(const std::string& name)
{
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

void dash_do_set_version(const std::string& name)
{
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

void update_action_buttons()
{
    const wsl::Distro* d = selected_distro();
    bool has = d != nullptr;
    enable_ctrl(s_start, has && !d->running);
    enable_ctrl(s_stop, has && d->running);
    enable_ctrl(s_restart, has);
    enable_ctrl(s_setdefault, has && !d->is_default);
    enable_ctrl(s_terminal, has);
    enable_ctrl(s_explorer, has);
    enable_ctrl(s_move, has);
    enable_ctrl(s_version, has);
    enable_ctrl(s_delete, has);
}

void update_selection_preview()
{
    const wsl::Distro* d = selected_distro();
    if (!d) return;
    wsl::RunOptions r;
    r.distribution = d->name;
    set_preview(wsl::run(r).to_string("wsl.exe"));
}

void populate_kpis()
{
    int total = static_cast<int>(g_app.distros.size());
    int running = 0;
    for (const wsl::Distro& d : g_app.distros) {
        if (d.running) ++running;
    }
    int stopped = total - running;
    set_text(s_kpi_val[0], std::to_string(total));
    set_text(s_kpi_val[1], std::to_string(running));
    set_text(s_kpi_val[2], std::to_string(stopped));
    set_text(s_kpi_val[3], g_app.defaultWslVersion > 0 ? std::to_string(g_app.defaultWslVersion) : std::string("-"));
}

std::string lower_copy(std::string s)
{
    return text::to_lower_ascii(std::move(s));
}

void populate_list()
{
    if (!s_list) return;
    std::string sel_name;
    const wsl::Distro* prev = selected_distro();
    if (prev) sel_name = prev->name;

    std::string q = lower_copy(text::trim(s_filter));
    lv_clear(s_list);
    int select_row = -1;
    for (size_t i = 0; i < g_app.distros.size(); ++i) {
        const wsl::Distro& d = g_app.distros[i];
        std::string state_label = d.running ? trs("dash.state.running") : trs("dash.state.stopped");
        std::string size = d.disk_size_bytes > 0 ? text::format_bytes(d.disk_size_bytes) : std::string("-");
        std::string location = !d.base_path.empty() ? d.base_path : d.disk_path;
        if (!q.empty()) {
            std::string hay = lower_copy(d.name + " " + d.state + " " + state_label + " " +
                                         std::to_string(d.version) + " " +
                                         (d.is_default ? trs("dash.yes") : trs("dash.no")) + " " +
                                         location + " " + size);
            if (hay.find(q) == std::string::npos) continue;
        }
        int row = lv_add_row(s_list, {d.name, state_label, d.version > 0 ? std::to_string(d.version) : std::string("-"),
                                      d.is_default ? trs("dash.yes") : trs("dash.no"), location, size},
                             static_cast<LPARAM>(i));
        if (!sel_name.empty() && d.name == sel_name) select_row = row;
    }
    if (select_row >= 0) {
        ListView_SetItemState(s_list, select_row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(s_list, select_row, FALSE);
    }
    populate_kpis();
    if (g_app.distros.empty()) {
        set_text(s_summary, trs("dash.empty"));
    } else {
        int running = static_cast<int>(std::count_if(g_app.distros.begin(), g_app.distros.end(),
                                                     [](const wsl::Distro& d) { return d.running; }));
        set_text(s_summary, trf("dash.summary", {std::to_string(g_app.distros.size()), std::to_string(running)}));
    }
    update_action_buttons();
}

void relocalize()
{
    set_text(s_new, trs("dash.new"));
    set_text(s_refresh, trs("btn.refresh"));
    set_text(s_shutdown, trs("dash.action.shutdown_all"));
    set_text(s_terminal, trs("dash.action.terminal"));
    set_text(s_start, trs("dash.action.start"));
    set_text(s_stop, trs("dash.action.stop"));
    set_text(s_restart, trs("dash.action.restart"));
    set_text(s_setdefault, trs("dash.action.set_default"));
    set_text(s_explorer, trs("dash.action.explorer"));
    set_text(s_move, trs("dash.action.move"));
    set_text(s_version, trs("dash.action.set_version"));
    set_text(s_delete, trs("dash.action.delete"));
    const char* kpi_keys[4] = {"dash.kpi.total", "dash.kpi.running", "dash.kpi.stopped", "dash.kpi.default_version"};
    for (int i = 0; i < 4; ++i) set_text(s_kpi_lbl[i], trs(kpi_keys[i]));
    SendMessageW(s_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("dash.search_hint")).c_str()));
    lv_set_columns(s_list, {
        {trs("dash.col.name"), 190},
        {trs("dash.col.state"), 100},
        {trs("dash.col.version"), 70},
        {trs("dash.col.default"), 80},
        {trs("dash.col.base_path"), 330},
        {trs("dash.col.disk_size"), 105},
    });
    populate_list();
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_DASHBOARD];
    int W = area.right - area.left;
    int x = area.left;
    int y = area.top + fl::scale_px(2);
    int gap = fl::scale_px(12);

    int heading_h = fl::line_height_kind(fl::FK_HEADING);
    int cap_h = fl::line_height_kind(fl::FK_CAPTION);
    int kpi_h = heading_h + cap_h + fl::scale_px(26);
    std::vector<uilayout::Rect> kpis = uilayout::kpi_rects(x, y, W, g_app.dpi, gap, kpi_h);
    for (size_t i = 0; i < kpis.size() && i < 4; ++i) {
        const uilayout::Rect& r = kpis[i];
        fl::host_decor_card(host, r.x, r.y, r.w, r.h);
        int total_h = heading_h + fl::scale_px(2) + cap_h;
        int top = r.y + (r.h - total_h) / 2;
        if (top < r.y + fl::scale_px(4)) top = r.y + fl::scale_px(4);
        MoveWindow(s_kpi_val[i], r.x + fl::scale_px(16), top, r.w - fl::scale_px(32), heading_h, TRUE);
        MoveWindow(s_kpi_lbl[i], r.x + fl::scale_px(16), top + heading_h + fl::scale_px(2),
                   r.w - fl::scale_px(32), cap_h, TRUE);
    }
    int kpi_bottom = y + uilayout::kpi_total_height(W, g_app.dpi, gap, kpi_h);
    int row_y = kpi_bottom + fl::scale_px(12);
    int field_h = ui_field_h();

    int search_w = fl::scale_px(300);
    if (search_w > W - fl::scale_px(160)) search_w = (W * 55) / 100;
    if (search_w < fl::scale_px(120)) search_w = fl::scale_px(120);
    MoveWindow(s_search, x, row_y, search_w, field_h, TRUE);
    int sum_h = cap_h + fl::scale_px(2);
    int sum_y = row_y + (field_h - sum_h) / 2;
    MoveWindow(s_summary, x + search_w + fl::scale_px(12), sum_y, W - search_w - fl::scale_px(12), sum_h, TRUE);

    int action_y = row_y + field_h + fl::scale_px(10);
    int btn_h = ui_button_h();
    std::vector<HWND> actions = {s_terminal, s_start, s_stop, s_restart, s_setdefault,
                                 s_explorer, s_move, s_version, s_delete};
    int after_actions = flow_buttons(g_app.hwnd, actions, x, action_y, x + W, btn_h, fl::scale_px(8), fl::scale_px(6));

    int list_y = after_actions + fl::scale_px(8);
    int list_h = area.bottom - list_y - fl::scale_px(2);
    if (list_h < fl::scale_px(140)) list_h = fl::scale_px(140);
    MoveWindow(s_list, x, list_y, W, list_h, TRUE);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_D_SEARCH && code == EN_CHANGE) {
        s_filter = get_text(s_search);
        populate_list();
        return true;
    }
    if (code != BN_CLICKED) return id >= ID_D_SEARCH && id <= ID_D_KPI_LBL_BASE + 10;
    switch (id) {
    case ID_D_NEW:
        switch_page(PAGE_INSTALL);
        return true;
    case ID_D_REFRESH:
        refresh_distros();
        refresh_online();
        return true;
    case ID_D_SHUTDOWN:
        if (!g_app.settings.confirm_destructive ||
            confirm_box(g_app.hwnd, trs("msg.confirm_shutdown"), trs("dlg.confirm_title"))) {
            wsl::Command c = wsl::shutdown();
            set_preview(c.to_string("wsl.exe"));
            run_wsl_async(c);
        }
        return true;
    default:
        break;
    }
    const wsl::Distro* d = selected_distro();
    if (!d) return true;
    std::string name = d->name;
    switch (id) {
    case ID_D_TERMINAL: open_cui_dialog(name); break;
    case ID_D_START: dash_do_start(name); break;
    case ID_D_STOP: dash_do_stop(name); break;
    case ID_D_RESTART: dash_do_restart(name); break;
    case ID_D_SETDEFAULT: dash_do_set_default(name); break;
    case ID_D_EXPLORER: open_wsl_explorer(name); break;
    case ID_D_MOVE: dash_do_move(name); break;
    case ID_D_SETVERSION: dash_do_set_version(name); break;
    case ID_D_DELETE: dash_do_delete(name); break;
    default: break;
    }
    return true;
}

bool handle_notify(NMHDR* hdr, LRESULT* result)
{
    if (!hdr || hdr->idFrom != ID_D_LIST) return false;
    if (hdr->code == LVN_ITEMCHANGED) {
        update_action_buttons();
        update_selection_preview();
        if (result) *result = 0;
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
    s_new = make_header_button(PAGE_DASHBOARD, ID_D_NEW, trs("dash.new"), fl::BtnStyle::Primary);
    s_refresh = make_header_button(PAGE_DASHBOARD, ID_D_REFRESH, trs("btn.refresh"), fl::BtnStyle::Secondary);
    s_shutdown = make_header_button(PAGE_DASHBOARD, ID_D_SHUTDOWN, trs("dash.action.shutdown_all"), fl::BtnStyle::Secondary);

    for (int i = 0; i < 4; ++i) {
        s_kpi_val[i] = make_heading(parent, ID_D_KPI_VAL_BASE + i, "0");
        s_kpi_lbl[i] = make_caption(parent, ID_D_KPI_LBL_BASE + i, "");
    }
    s_search = make_edit(parent, ID_D_SEARCH);
    s_summary = make_caption(parent, ID_D_SUMMARY, "");
    s_list = make_list(parent, ID_D_LIST);

    s_terminal = make_button_style(parent, ID_D_TERMINAL, "", fl::BtnStyle::Secondary);
    s_start = make_button_style(parent, ID_D_START, "", fl::BtnStyle::Secondary);
    s_stop = make_button_style(parent, ID_D_STOP, "", fl::BtnStyle::Secondary);
    s_restart = make_button_style(parent, ID_D_RESTART, "", fl::BtnStyle::Secondary);
    s_setdefault = make_button_style(parent, ID_D_SETDEFAULT, "", fl::BtnStyle::Secondary);
    s_explorer = make_button_style(parent, ID_D_EXPLORER, "", fl::BtnStyle::Secondary);
    s_move = make_button_style(parent, ID_D_MOVE, "", fl::BtnStyle::Secondary);
    s_version = make_button_style(parent, ID_D_SETVERSION, "", fl::BtnStyle::Secondary);
    s_delete = make_button_style(parent, ID_D_DELETE, "", fl::BtnStyle::Danger);

    g_page_hooks[PAGE_DASHBOARD].layout = layout;
    g_page_hooks[PAGE_DASHBOARD].relocalize = relocalize;
    g_page_hooks[PAGE_DASHBOARD].on_distros = populate_list;
    g_page_hooks[PAGE_DASHBOARD].command = handle_command;
    g_page_hooks[PAGE_DASHBOARD].notify = handle_notify;

    relocalize();
}
