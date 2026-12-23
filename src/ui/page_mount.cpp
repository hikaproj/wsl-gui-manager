// WSL GUI Manager - Disk / VHD mount page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

namespace {

enum {
    ID_M_PATH = 1401,
    ID_M_BROWSE = 1402,
    ID_M_LISTDISKS = 1403,
    ID_M_VHD = 1404,
    ID_M_BARE = 1405,
    ID_M_TYPE = 1406,
    ID_M_OPTIONS = 1407,
    ID_M_PARTITION = 1408,
    ID_M_NAME = 1409,
    ID_M_MOUNT = 1410,
    ID_M_UNMOUNT = 1411,
    ID_M_UNMOUNT_ALL = 1412,
    ID_M_LBL_BASE = 1420,
};

HWND s_path = nullptr;
HWND s_browse = nullptr;
HWND s_listdisks = nullptr;
HWND s_vhd = nullptr;
HWND s_bare = nullptr;
HWND s_type = nullptr;
HWND s_options = nullptr;
HWND s_partition = nullptr;
HWND s_name = nullptr;
HWND s_mount = nullptr;
HWND s_unmount = nullptr;
HWND s_unmount_all = nullptr;
HWND s_labels[5]{};
HWND s_hint = nullptr;

void update_preview()
{
    wsl::MountOptions o;
    o.disk_path = text::trim(get_text(s_path));
    if (o.disk_path.empty()) {
        set_preview("");
        return;
    }
    o.vhd = is_checked(s_vhd);
    o.bare = is_checked(s_bare);
    o.type = text::trim(combo_text(s_type));
    o.options = text::trim(get_text(s_options));
    o.partition = text::trim(get_text(s_partition));
    o.name = text::trim(get_text(s_name));
    set_preview(wsl::mount_disk(o).to_string("wsl.exe"));
}

void relocalize()
{
    const char* keys[5] = {"mount.disk_path", "mount.type", "mount.options", "mount.partition", "mount.name"};
    for (int i = 0; i < 5; ++i) set_text(s_labels[i], trs(keys[i]));
    set_text(s_browse, trs("mount.browse_vhd"));
    set_text(s_listdisks, trs("mount.list_disks"));
    set_text(s_vhd, trs("mount.vhd"));
    set_text(s_bare, trs("mount.bare"));
    set_text(s_mount, trs("mount.mount_btn"));
    set_text(s_unmount, trs("mount.unmount_btn"));
    set_text(s_unmount_all, trs("mount.unmount_all_btn"));
    set_text(s_hint, trs("mount.hint_admin"));
    SendMessageW(s_type, EM_SETCUEBANNER, 0, 0);
    std::string cur = combo_text(s_type);
    combo_reset(s_type);
    combo_add(s_type, "ext4");
    combo_add(s_type, "vfat");
    combo_add(s_type, "exfat");
    combo_add(s_type, "ntfs");
    combo_add(s_type, "btrfs");
    set_text(s_type, cur.empty() ? "ext4" : cur);
    SendMessageW(s_path, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("mount.path_hint")).c_str()));
    SendMessageW(s_options, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("mount.options_hint")).c_str()));
    SendMessageW(s_type, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("mount.type_hint")).c_str()));
    update_preview();
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_MOUNT];
    int x = area.left;
    int y = area.top;
    int W = area.right - area.left;
    int pad = fl::scale_px(16);
    int field_h = ui_field_h();
    int btn_h = ui_button_h();
    int step = field_h + fl::scale_px(10);
    int inner_x = x + pad;
    int inner_w = W - pad * 2;
    if (inner_w < fl::scale_px(200)) inner_w = fl::scale_px(200);

    int lw = max_label_width({s_labels[0], s_labels[2], s_labels[4]}, fl::scale_px(100)) + fl::scale_px(10);
    if (lw > inner_w - fl::scale_px(240)) lw = inner_w - fl::scale_px(240);
    if (lw < fl::scale_px(60)) lw = fl::scale_px(60);
    int cx = inner_x + lw;
    int cw = inner_w - lw;
    int ry = y + pad;

    int browse_w = button_w_fit(s_browse, fl::scale_px(96));
    move_label(s_labels[0], inner_x, ry, field_h, lw - fl::scale_px(6));
    int path_w = cw - browse_w - fl::scale_px(6);
    if (path_w < fl::scale_px(60)) path_w = fl::scale_px(60);
    MoveWindow(s_path, cx, ry, path_w, field_h, TRUE);
    if (cx + path_w + fl::scale_px(6) + browse_w > inner_x + inner_w) {
        browse_w = inner_x + inner_w - (cx + path_w + fl::scale_px(6));
        if (browse_w < fl::scale_px(50)) browse_w = fl::scale_px(50);
    }
    MoveWindow(s_browse, cx + path_w + fl::scale_px(6), ry, browse_w, field_h, TRUE);
    ry += step;

    int half = (inner_w - fl::scale_px(16)) / 2;
    int hv = checkbox_h(s_vhd, half);
    int hb = checkbox_h(s_bare, half);
    int h = hv > hb ? hv : hb;
    MoveWindow(s_vhd, inner_x, ry, half, hv, TRUE);
    MoveWindow(s_bare, inner_x + half + fl::scale_px(16), ry, half, hb, TRUE);
    ry += h + fl::scale_px(10);

    // Type + partition row (wraps the partition field to a second line if needed)
    int lw1 = text_w_for(s_labels[1], get_text(s_labels[1])) + fl::scale_px(10);
    if (lw1 < fl::scale_px(44)) lw1 = fl::scale_px(44);
    int type_w = fl::scale_px(140);
    int lw3 = text_w_for(s_labels[3], get_text(s_labels[3])) + fl::scale_px(10);
    if (lw3 < fl::scale_px(44)) lw3 = fl::scale_px(44);
    int part_w = fl::scale_px(88);
    move_label(s_labels[1], inner_x, ry, field_h, lw1);
    int tx = inner_x + lw1;
    if (tx + type_w > inner_x + inner_w) type_w = inner_x + inner_w - tx;
    if (type_w < fl::scale_px(60)) type_w = fl::scale_px(60);
    MoveWindow(s_type, tx, ry, type_w, fl::scale_px(200), TRUE);
    int px = tx + type_w + fl::scale_px(16);
    if (px + lw3 + part_w <= inner_x + inner_w) {
        move_label(s_labels[3], px, ry, field_h, lw3);
        MoveWindow(s_partition, px + lw3, ry, part_w, field_h, TRUE);
        ry += step;
    } else {
        ry += step;
        move_label(s_labels[3], inner_x, ry, field_h, lw);
        int pw = cw;
        if (pw < fl::scale_px(60)) pw = fl::scale_px(60);
        MoveWindow(s_partition, cx, ry, pw > fl::scale_px(160) ? fl::scale_px(160) : pw, field_h, TRUE);
        ry += step;
    }

    move_label(s_labels[2], inner_x, ry, field_h, lw - fl::scale_px(6));
    MoveWindow(s_options, cx, ry, cw, field_h, TRUE);
    ry += step;

    move_label(s_labels[4], inner_x, ry, field_h, lw - fl::scale_px(6));
    MoveWindow(s_name, cx, ry, cw, field_h, TRUE);
    ry += step + fl::scale_px(4);

    std::vector<HWND> btns = {s_mount, s_unmount, s_unmount_all, s_listdisks};
    ry = flow_buttons(g_app.hwnd, btns, inner_x, ry, inner_x + inner_w, btn_h, fl::scale_px(8), fl::scale_px(6));
    ry += fl::scale_px(10);
    int hint_h = wrap_h_for(s_hint, inner_w);
    MoveWindow(s_hint, inner_x, ry, inner_w, hint_h, TRUE);
    ry += hint_h + pad;

    int card_h = ry - y;
    int avail = area.bottom - area.top;
    if (card_h < avail) card_h = avail;
    fl::host_decor_card(host, x, y, W, card_h);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (code == BN_CLICKED) {
        switch (id) {
        case ID_M_BROWSE: {
            std::string file;
            if (open_file_dialog(g_app.hwnd, trs("filter.vhd"), trs("mount.browse_vhd"), &file)) {
                set_text(s_path, file);
                set_checked(s_vhd, true);
                update_preview();
            }
            return true;
        }
        case ID_M_LISTDISKS:
            run_command_async(tray::build_list_disks_command(), trs("mount.list_disks"), nullptr, true);
            return true;
        case ID_M_MOUNT: {
            wsl::MountOptions o;
            o.disk_path = text::trim(get_text(s_path));
            if (o.disk_path.empty()) { set_status(trs("err.need_disk")); return true; }
            o.vhd = is_checked(s_vhd);
            o.bare = is_checked(s_bare);
            o.type = text::trim(combo_text(s_type));
            o.options = text::trim(get_text(s_options));
            o.partition = text::trim(get_text(s_partition));
            o.name = text::trim(get_text(s_name));
            if (!o.partition.empty()) {
                for (char c : o.partition) {
                    if (c < '0' || c > '9') {
                        set_status(trs("err.invalid_int"));
                        return true;
                    }
                }
            }
            wsl::Command cmd = wsl::mount_disk(o);
            set_preview(cmd.to_string("wsl.exe"));
            log_append(trs("status.need_admin"));
            run_wsl_async(cmd, nullptr, true, false);
            return true;
        }
        case ID_M_UNMOUNT: {
            std::string p = text::trim(get_text(s_path));
            if (p.empty()) { set_status(trs("err.need_disk")); return true; }
            wsl::Command cmd = wsl::unmount(p);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd, nullptr, true, false);
            return true;
        }
        case ID_M_UNMOUNT_ALL: {
            wsl::Command cmd = wsl::unmount();
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd, nullptr, true, false);
            return true;
        }
        case ID_M_VHD:
        case ID_M_BARE:
            update_preview();
            return true;
        default:
            break;
        }
    }
    if (id == ID_M_PATH || id == ID_M_OPTIONS || id == ID_M_PARTITION || id == ID_M_NAME) {
        if (code == EN_CHANGE) update_preview();
        return true;
    }
    if (id == ID_M_TYPE && (code == CBN_EDITCHANGE || code == CBN_SELCHANGE)) {
        update_preview();
        return true;
    }
    return id >= ID_M_PATH && id <= ID_M_LBL_BASE + 10;
}

} // namespace

void mount_create()
{
    HWND parent = g_app.hwnd;
    for (int i = 0; i < 5; ++i) s_labels[i] = make_static(parent, ID_M_LBL_BASE + i, "");
    s_path = make_edit(parent, ID_M_PATH);
    s_browse = make_button_style(parent, ID_M_BROWSE, "", fl::BtnStyle::Secondary);
    s_listdisks = make_button_style(parent, ID_M_LISTDISKS, "", fl::BtnStyle::Secondary);
    s_vhd = make_check(parent, ID_M_VHD, "");
    s_bare = make_check(parent, ID_M_BARE, "");
    s_type = make_combo(parent, ID_M_TYPE, true);
    s_options = make_edit(parent, ID_M_OPTIONS);
    s_partition = make_edit(parent, ID_M_PARTITION);
    s_name = make_edit(parent, ID_M_NAME);
    s_mount = make_button_style(parent, ID_M_MOUNT, "", fl::BtnStyle::Primary);
    s_unmount = make_button_style(parent, ID_M_UNMOUNT, "", fl::BtnStyle::Secondary);
    s_unmount_all = make_button_style(parent, ID_M_UNMOUNT_ALL, "", fl::BtnStyle::Secondary);
    s_hint = make_caption(parent, ID_M_LBL_BASE + 9, "");

    g_page_hooks[PAGE_MOUNT].layout = layout;
    g_page_hooks[PAGE_MOUNT].relocalize = relocalize;
    g_page_hooks[PAGE_MOUNT].command = handle_command;

    relocalize();
}
