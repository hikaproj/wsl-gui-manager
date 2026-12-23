// WSL GUI Manager - Install / create new distribution page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

namespace {

enum {
    ID_I_SEARCH = 1101,
    ID_I_LIST = 1102,
    ID_I_DISTRO = 1103,
    ID_I_NAME = 1104,
    ID_I_LOC = 1105,
    ID_I_LOC_BROWSE = 1106,
    ID_I_FROM = 1107,
    ID_I_FROM_BROWSE = 1108,
    ID_I_VERSION = 1109,
    ID_I_VHDSIZE = 1110,
    ID_I_REFRESH = 1111,
    ID_I_WEB = 1112,
    ID_I_NOLAUNCH = 1113,
    ID_I_NODIST = 1114,
    ID_I_WSL1 = 1115,
    ID_I_INBOX = 1116,
    ID_I_FIXEDVHD = 1117,
    ID_I_LEGACY = 1118,
    ID_I_INSTALL = 1119,
    ID_I_HINT = 1120,
    ID_I_LBL_BASE = 1140,
};

HWND s_search = nullptr;
HWND s_list = nullptr;
HWND s_distro = nullptr;
HWND s_name = nullptr;
HWND s_loc = nullptr;
HWND s_loc_browse = nullptr;
HWND s_from = nullptr;
HWND s_from_browse = nullptr;
HWND s_version = nullptr;
HWND s_vhdsize = nullptr;
HWND s_refresh = nullptr;
HWND s_web = nullptr;
HWND s_nolaunch = nullptr;
HWND s_nodist = nullptr;
HWND s_wsl1 = nullptr;
HWND s_inbox = nullptr;
HWND s_fixedvhd = nullptr;
HWND s_legacy = nullptr;
HWND s_install = nullptr;
HWND s_hint = nullptr;
HWND s_labels[7]{};
std::string s_filter;

void update_preview()
{
    wsl::InstallOptions o;
    o.legacy = is_checked(s_legacy);
    o.distribution = text::trim(get_text(s_distro));
    o.name = text::trim(get_text(s_name));
    o.location = text::trim(get_text(s_loc));
    o.from_file = text::trim(get_text(s_from));
    int vidx = combo_selected(s_version);
    o.version = vidx == 1 ? 1 : (vidx == 2 ? 2 : 0);
    o.vhd_size = text::trim(get_text(s_vhdsize));
    o.web_download = is_checked(s_web);
    o.no_launch = is_checked(s_nolaunch);
    o.no_distribution = is_checked(s_nodist);
    o.enable_wsl1 = is_checked(s_wsl1);
    o.inbox = is_checked(s_inbox);
    o.fixed_vhd = is_checked(s_fixedvhd);
    wsl::Command cmd = wsl::install(o);
    set_preview(cmd.to_string("wsl.exe"));
}

void populate_online()
{
    if (!s_list) return;
    lv_clear(s_list);
    std::string q = text::to_lower_ascii(text::trim(s_filter));
    for (size_t i = 0; i < g_app.online.size(); ++i) {
        const wsl::OnlineDistro& o = g_app.online[i];
        if (!q.empty()) {
            std::string hay = text::to_lower_ascii(o.name + " " + o.friendly_name);
            if (hay.find(q) == std::string::npos) continue;
        }
        lv_add_row(s_list, {o.name, o.friendly_name}, static_cast<LPARAM>(i));
    }
}

void relocalize()
{
    set_text(s_refresh, trs("btn.refresh"));
    set_text(s_loc_browse, trs("btn.browse"));
    set_text(s_from_browse, trs("btn.browse"));
    set_text(s_web, trs("install.web_download"));
    set_text(s_nolaunch, trs("install.no_launch"));
    set_text(s_nodist, trs("install.no_distribution"));
    set_text(s_wsl1, trs("install.enable_wsl1"));
    set_text(s_inbox, trs("install.inbox"));
    set_text(s_fixedvhd, trs("install.fixed_vhd"));
    set_text(s_legacy, trs("install.legacy"));
    set_text(s_install, trs("install.install_btn"));
    set_text(s_hint, trs("install.hint_admin"));
    const char* label_keys[7] = {"install.distribution", "install.name", "install.location", "install.from_file",
                                 "install.version", "install.vhd_size", "install.online_title"};
    for (int i = 0; i < 7; ++i) {
        set_text(s_labels[i], trs(label_keys[i]));
    }
    SendMessageW(s_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("lbl.search")).c_str()));
    combo_reset(s_version);
    combo_add(s_version, trs("install.version_default"));
    combo_add(s_version, "1");
    combo_add(s_version, "2");
    combo_set_index(s_version, 0);
    lv_set_columns(s_list, {{trs("install.col.name"), 170}, {trs("install.col.friendly"), 250}});
    populate_online();
    update_preview();
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_INSTALL];
    int x = area.left;
    int y = area.top;
    int W = area.right - area.left;
    int gap = fl::scale_px(12);
    int pad = fl::scale_px(16);
    int field_h = ui_field_h();
    int btn_h = ui_button_h();
    int sec_h = fl::line_height_kind(fl::FK_SECTION) + fl::scale_px(2);

    int left_w = (W - gap) * 42 / 100;
    if (left_w < fl::scale_px(220)) left_w = fl::scale_px(220);
    if (left_w > W - gap - fl::scale_px(300)) left_w = W - gap - fl::scale_px(300);
    if (left_w < fl::scale_px(160)) left_w = fl::scale_px(160);
    int rx = x + left_w + gap;
    int right_w = W - left_w - gap;
    if (right_w < fl::scale_px(280)) right_w = fl::scale_px(280);
    int inner_w = right_w - pad * 2;

    // Right column: form
    std::vector<HWND> form_labels = {s_labels[0], s_labels[1], s_labels[2], s_labels[3], s_labels[4]};
    int label_w = max_label_width(form_labels, fl::scale_px(90)) + fl::scale_px(10);
    if (label_w > inner_w - fl::scale_px(160)) label_w = inner_w - fl::scale_px(160);
    if (label_w < fl::scale_px(60)) label_w = fl::scale_px(60);
    int cx = rx + pad + label_w;
    int cw = inner_w - label_w;
    int ry = y + pad;
    int row_h = field_h + fl::scale_px(8);
    int small_btn = button_w_fit(s_loc_browse, fl::scale_px(56));
    int small_btn2 = button_w_fit(s_from_browse, fl::scale_px(56));
    int browse_w = small_btn > small_btn2 ? small_btn : small_btn2;

    move_label(s_labels[0], rx + pad, ry, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_distro, cx, ry, cw, fl::scale_px(200), TRUE);
    ry += row_h;
    move_label(s_labels[1], rx + pad, ry, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_name, cx, ry, cw, field_h, TRUE);
    ry += row_h;
    move_label(s_labels[2], rx + pad, ry, field_h, label_w - fl::scale_px(6));
    int edit_w = cw - browse_w - fl::scale_px(6);
    if (edit_w < fl::scale_px(40)) edit_w = fl::scale_px(40);
    MoveWindow(s_loc, cx, ry, edit_w, field_h, TRUE);
    MoveWindow(s_loc_browse, cx + edit_w + fl::scale_px(6), ry, browse_w, field_h, TRUE);
    ry += row_h;
    move_label(s_labels[3], rx + pad, ry, field_h, label_w - fl::scale_px(6));
    MoveWindow(s_from, cx, ry, edit_w, field_h, TRUE);
    MoveWindow(s_from_browse, cx + edit_w + fl::scale_px(6), ry, browse_w, field_h, TRUE);
    ry += row_h;
    move_label(s_labels[4], rx + pad, ry, field_h, label_w - fl::scale_px(6));
    int ver_w = fl::scale_px(96);
    if (ver_w > cw - fl::scale_px(70)) ver_w = cw - fl::scale_px(70);
    if (ver_w < fl::scale_px(56)) ver_w = fl::scale_px(56);
    int vs_w = cw - ver_w - fl::scale_px(8);
    if (vs_w < fl::scale_px(44)) vs_w = fl::scale_px(44);
    MoveWindow(s_version, cx, ry, ver_w, fl::scale_px(200), TRUE);
    MoveWindow(s_vhdsize, cx + ver_w + fl::scale_px(8), ry, vs_w, field_h, TRUE);
    ry += row_h + fl::scale_px(2);

    // Check boxes: full width for the legacy option, then three two-column rows.
    int col_gap = fl::scale_px(12);
    int colw = (inner_w - col_gap) / 2;
    int lh = checkbox_h(s_legacy, inner_w);
    MoveWindow(s_legacy, rx + pad, ry, inner_w, lh, TRUE);
    ry += lh + fl::scale_px(6);
    HWND pairs[3][2] = {{s_web, s_nolaunch}, {s_nodist, s_wsl1}, {s_inbox, s_fixedvhd}};
    for (int i = 0; i < 3; ++i) {
        int ha = checkbox_h(pairs[i][0], colw);
        int hb = checkbox_h(pairs[i][1], colw);
        int h = ha > hb ? ha : hb;
        MoveWindow(pairs[i][0], rx + pad, ry, colw, ha, TRUE);
        MoveWindow(pairs[i][1], rx + pad + colw + col_gap, ry, colw, hb, TRUE);
        ry += h + fl::scale_px(6);
    }

    // Install action + hint
    int install_w = button_w_fit(s_install, fl::scale_px(140));
    int hint_x = rx + pad + install_w + fl::scale_px(12);
    int hint_w = inner_w - install_w - fl::scale_px(12);
    int hint_h = hint_w > fl::scale_px(20) ? wrap_h_for(s_hint, hint_w) : 0;
    int action_h = btn_h > hint_h ? btn_h : hint_h;
    MoveWindow(s_install, rx + pad, ry, install_w, btn_h, TRUE);
    if (hint_w > fl::scale_px(20)) {
        int hy = ry + (action_h - hint_h) / 2;
        MoveWindow(s_hint, hint_x, hy, hint_w, hint_h, TRUE);
    }
    ry += action_h + pad;

    int card_h = ry - y;
    if (card_h < fl::scale_px(380)) card_h = fl::scale_px(380);

    fl::host_decor_card(host, x, y, left_w, card_h);
    fl::host_decor_card(host, rx, y, right_w, card_h);

    // Left column: online catalog
    MoveWindow(s_labels[6], x + pad, y + fl::scale_px(12), left_w - pad * 2, sec_h, TRUE);
    int row2 = y + fl::scale_px(12) + sec_h + fl::scale_px(8);
    int refresh_w = button_w_fit(s_refresh, fl::scale_px(72));
    int search_w = left_w - pad * 2 - refresh_w - fl::scale_px(6);
    if (search_w < fl::scale_px(60)) search_w = fl::scale_px(60);
    MoveWindow(s_search, x + pad, row2, search_w, field_h, TRUE);
    MoveWindow(s_refresh, x + left_w - pad - refresh_w, row2, refresh_w, field_h, TRUE);
    int list_y = row2 + field_h + fl::scale_px(8);
    int list_h = y + card_h - pad - list_y;
    if (list_h < fl::scale_px(80)) list_h = fl::scale_px(80);
    MoveWindow(s_list, x + pad, list_y, left_w - pad * 2, list_h, TRUE);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_I_SEARCH && code == EN_CHANGE) {
        s_filter = get_text(s_search);
        populate_online();
        return true;
    }
    if (code == BN_CLICKED) {
        if (id == ID_I_REFRESH) {
            refresh_online();
            return true;
        }
        if (id == ID_I_LOC_BROWSE) {
            std::string dir;
            if (browse_folder(g_app.hwnd, trs("transfer.browse_folder"), &dir)) set_text(s_loc, dir);
            return true;
        }
        if (id == ID_I_FROM_BROWSE) {
            std::string file;
            if (open_file_dialog(g_app.hwnd, trs("filter.archives"), trs("install.from_file"), &file)) {
                set_text(s_from, file);
                if (text::trim(get_text(s_distro)).empty()) {
                    set_text(s_distro, templates::suggest_distro_name(file));
                }
                update_preview();
            }
            return true;
        }
        if (id == ID_I_INSTALL) {
            wsl::InstallOptions o;
            o.legacy = is_checked(s_legacy);
            o.distribution = text::trim(get_text(s_distro));
            o.name = text::trim(get_text(s_name));
            o.location = text::trim(get_text(s_loc));
            o.from_file = text::trim(get_text(s_from));
            int vidx = combo_selected(s_version);
            o.version = vidx == 1 ? 1 : (vidx == 2 ? 2 : 0);
            o.vhd_size = text::trim(get_text(s_vhdsize));
            o.web_download = is_checked(s_web);
            o.no_launch = is_checked(s_nolaunch);
            o.no_distribution = is_checked(s_nodist);
            o.enable_wsl1 = is_checked(s_wsl1);
            o.inbox = is_checked(s_inbox);
            o.fixed_vhd = is_checked(s_fixedvhd);
            if (!o.legacy) {
                if (!o.distribution.empty() && !wsl::is_valid_distro_name(o.distribution)) {
                    set_status(trs("err.invalid_distro_name"));
                    return true;
                }
                if (o.distribution.empty() && o.from_file.empty() && !o.no_distribution) {
                    set_status(trs("err.need_distro"));
                    return true;
                }
            }
            if (!o.vhd_size.empty() && !wsl::is_valid_size_string(o.vhd_size)) {
                set_status(trs("err.invalid_size"));
                return true;
            }
            wsl::Command cmd = wsl::install(o);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd, nullptr, true, false);
            return true;
        }
        if (id >= ID_I_WEB && id <= ID_I_LEGACY) {
            update_preview();
            return true;
        }
    }
    if (id == ID_I_DISTRO || id == ID_I_NAME || id == ID_I_LOC || id == ID_I_FROM || id == ID_I_VHDSIZE) {
        if (code == EN_CHANGE || code == CBN_EDITCHANGE || code == CBN_SELCHANGE) {
            update_preview();
        }
        return true;
    }
    if (id == ID_I_VERSION && code == CBN_SELCHANGE) {
        update_preview();
        return true;
    }
    return id >= ID_I_SEARCH && id <= ID_I_LBL_BASE + 10;
}

bool handle_notify(NMHDR* hdr, LRESULT* result)
{
    if (!hdr || hdr->idFrom != ID_I_LIST) return false;
    if (hdr->code == LVN_ITEMCHANGED) {
        int row = lv_selected(s_list);
        if (row >= 0) {
            LVITEMW item{};
            item.mask = LVIF_PARAM;
            item.iItem = row;
            if (SendMessageW(s_list, LVM_GETITEMW, 0, reinterpret_cast<LPARAM>(&item))) {
                size_t idx = static_cast<size_t>(item.lParam);
                if (idx < g_app.online.size()) {
                    set_text(s_distro, g_app.online[idx].name);
                    update_preview();
                }
            }
        }
        if (result) *result = 0;
        return true;
    }
    if (hdr->code == NM_DBLCLK) {
        int row = lv_selected(s_list);
        if (row >= 0) handle_command(nullptr, ID_I_INSTALL, BN_CLICKED);
        if (result) *result = 0;
        return true;
    }
    return false;
}

} // namespace

void install_create()
{
    HWND parent = g_app.hwnd;
    s_labels[6] = make_section(parent, ID_I_LBL_BASE + 6, "");
    s_search = make_edit(parent, ID_I_SEARCH);
    s_refresh = make_button_style(parent, ID_I_REFRESH, "", fl::BtnStyle::Secondary);
    s_list = make_list(parent, ID_I_LIST);
    for (int i = 0; i < 6; ++i) {
        s_labels[i] = make_static(parent, ID_I_LBL_BASE + i, "");
    }
    s_distro = make_combo(parent, ID_I_DISTRO, true);
    s_name = make_edit(parent, ID_I_NAME);
    s_loc = make_edit(parent, ID_I_LOC);
    s_loc_browse = make_button_style(parent, ID_I_LOC_BROWSE, "", fl::BtnStyle::Secondary);
    s_from = make_edit(parent, ID_I_FROM);
    s_from_browse = make_button_style(parent, ID_I_FROM_BROWSE, "", fl::BtnStyle::Secondary);
    s_version = make_combo(parent, ID_I_VERSION, false);
    s_vhdsize = make_edit(parent, ID_I_VHDSIZE);
    s_legacy = make_check(parent, ID_I_LEGACY, "");
    s_web = make_check(parent, ID_I_WEB, "");
    s_nolaunch = make_check(parent, ID_I_NOLAUNCH, "");
    s_nodist = make_check(parent, ID_I_NODIST, "");
    s_wsl1 = make_check(parent, ID_I_WSL1, "");
    s_inbox = make_check(parent, ID_I_INBOX, "");
    s_fixedvhd = make_check(parent, ID_I_FIXEDVHD, "");
    s_install = make_button_style(parent, ID_I_INSTALL, "", fl::BtnStyle::Primary);
    s_hint = make_caption(parent, ID_I_HINT, "");

    g_page_hooks[PAGE_INSTALL].layout = layout;
    g_page_hooks[PAGE_INSTALL].relocalize = relocalize;
    g_page_hooks[PAGE_INSTALL].on_online = populate_online;
    g_page_hooks[PAGE_INSTALL].command = handle_command;
    g_page_hooks[PAGE_INSTALL].notify = handle_notify;

    relocalize();
}

void install_prefill_from_file(const std::string& file_path)
{
    if (!s_from) return;
    set_text(s_from, file_path);
    if (text::trim(get_text(s_distro)).empty()) {
        set_text(s_distro, templates::suggest_distro_name(file_path));
    }
    update_preview();
    switch_page(PAGE_INSTALL);
    set_status(trf("status.template_loaded", {narrow(widen(file_path).substr(widen(file_path).find_last_of(L"\\/") + 1)), trs("tab.install")}));
}
