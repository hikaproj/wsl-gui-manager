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
    int left_w = (W - gap) * 42 / 100;
    if (left_w < fl::scale_px(200)) left_w = fl::scale_px(200);
    int rx = x + left_w + gap;
    int right_w = W - left_w - gap;
    if (right_w < fl::scale_px(280)) right_w = fl::scale_px(280);
    int avail_h = area.bottom - area.top;
    int card_h = avail_h < fl::scale_px(358) ? fl::scale_px(358) : avail_h;
    fl::host_decor_card(host, x, y, left_w, card_h);
    fl::host_decor_card(host, rx, y, right_w, card_h);

    // Left column: online catalog
    MoveWindow(s_labels[6], x + pad, y + fl::scale_px(10), left_w - pad * 2, fl::scale_px(24), TRUE);
    int row2 = y + fl::scale_px(42);
    int refresh_w = fl::scale_px(74);
    MoveWindow(s_search, x + pad, row2, left_w - pad * 2 - refresh_w - fl::scale_px(6), fl::scale_px(28), TRUE);
    MoveWindow(s_refresh, x + left_w - pad - refresh_w, row2, refresh_w, fl::scale_px(28), TRUE);
    int list_y = row2 + fl::scale_px(28) + fl::scale_px(8);
    int list_h = y + card_h - pad - list_y;
    if (list_h < fl::scale_px(80)) list_h = fl::scale_px(80);
    MoveWindow(s_list, x + pad, list_y, left_w - pad * 2, list_h, TRUE);

    // Right column: form
    int lx = rx + pad;
    int inner_w = right_w - pad * 2;
    int label_w = fl::scale_px(118);
    int cx = lx + label_w;
    int cw = inner_w - label_w;
    int ry = y + fl::scale_px(14);
    int row_h = fl::scale_px(32);
    int fh = fl::scale_px(28);
    int small_btn = fl::scale_px(64);

    HWND fields[6] = {s_distro, s_name, s_loc, s_from, s_version, s_vhdsize};
    (void)fields;
    MoveWindow(s_labels[0], lx, ry + fl::scale_px(4), label_w, fl::scale_px(20), TRUE);
    MoveWindow(s_distro, cx, ry, cw, fl::scale_px(200), TRUE);
    ry += row_h;
    MoveWindow(s_labels[1], lx, ry + fl::scale_px(4), label_w, fl::scale_px(20), TRUE);
    MoveWindow(s_name, cx, ry, cw, fh, TRUE);
    ry += row_h;
    MoveWindow(s_labels[2], lx, ry + fl::scale_px(4), label_w, fl::scale_px(20), TRUE);
    MoveWindow(s_loc, cx, ry, cw - small_btn - fl::scale_px(6), fh, TRUE);
    MoveWindow(s_loc_browse, cx + cw - small_btn, ry, small_btn, fh, TRUE);
    ry += row_h;
    MoveWindow(s_labels[3], lx, ry + fl::scale_px(4), label_w, fl::scale_px(20), TRUE);
    MoveWindow(s_from, cx, ry, cw - small_btn - fl::scale_px(6), fh, TRUE);
    MoveWindow(s_from_browse, cx + cw - small_btn, ry, small_btn, fh, TRUE);
    ry += row_h;
    MoveWindow(s_labels[4], lx, ry + fl::scale_px(4), label_w, fl::scale_px(20), TRUE);
    MoveWindow(s_version, cx, ry, fl::scale_px(96), fl::scale_px(200), TRUE);
    MoveWindow(s_vhdsize, cx + fl::scale_px(104), ry, cw - fl::scale_px(104), fh, TRUE);
    ry += row_h + fl::scale_px(2);

    // Toggle switches
    int th = fl::scale_px(26);
    MoveWindow(s_legacy, lx, ry, inner_w, th, TRUE);
    ry += fl::scale_px(28);
    int colw = inner_w / 2;
    MoveWindow(s_web, lx, ry, colw, th, TRUE);
    MoveWindow(s_nolaunch, lx + colw, ry, colw, th, TRUE);
    ry += fl::scale_px(28);
    MoveWindow(s_nodist, lx, ry, colw, th, TRUE);
    MoveWindow(s_wsl1, lx + colw, ry, colw, th, TRUE);
    ry += fl::scale_px(28);
    MoveWindow(s_inbox, lx, ry, colw, th, TRUE);
    MoveWindow(s_fixedvhd, lx + colw, ry, colw, th, TRUE);
    ry += fl::scale_px(32);
    MoveWindow(s_install, lx, ry, fl::scale_px(150), fl::scale_px(34), TRUE);
    MoveWindow(s_hint, lx + fl::scale_px(160), ry + fl::scale_px(6), inner_w - fl::scale_px(160), fl::scale_px(44), TRUE);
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
