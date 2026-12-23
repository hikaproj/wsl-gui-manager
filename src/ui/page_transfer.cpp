// WSL GUI Manager - Import / Export / Move / Manage page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace {

enum {
    ID_T_ACTIVE = 1201,
    ID_T_EXP_FILE = 1202,
    ID_T_EXP_BROWSE = 1203,
    ID_T_EXP_VHD = 1204,
    ID_T_EXP_BTN = 1205,
    ID_T_IMP_DISTRO = 1206,
    ID_T_IMP_LOC = 1207,
    ID_T_IMP_LOC_BROWSE = 1208,
    ID_T_IMP_FILE = 1209,
    ID_T_IMP_FILE_BROWSE = 1210,
    ID_T_IMP_VHD = 1211,
    ID_T_IMP_VERSION = 1212,
    ID_T_IMP_BTN = 1213,
    ID_T_INP_DISTRO = 1214,
    ID_T_INP_FILE = 1215,
    ID_T_INP_FILE_BROWSE = 1216,
    ID_T_INP_BTN = 1217,
    ID_T_MNG_LOC = 1218,
    ID_T_MNG_LOC_BROWSE = 1219,
    ID_T_MNG_MOVE_BTN = 1220,
    ID_T_MNG_USER = 1221,
    ID_T_MNG_USER_BTN = 1222,
    ID_T_MNG_SPARSE = 1223,
    ID_T_MNG_SPARSE_BTN = 1224,
    ID_T_MNG_RESIZE = 1225,
    ID_T_MNG_RESIZE_BTN = 1226,
    ID_T_MNG_COMPACT = 1227,
    ID_T_LBL_BASE = 1240, // 1240..1270
};

// 0 active, 1 export title, 2 file, 3 import title, 4 import distro, 5 location, 6 file, 7 version,
// 8 inplace title, 9 distro, 10 file, 11 manage title, 12 move location, 13 user, 14 sparse,
// 15 resize, 16 hints (fallback), 17 compact hint, 18 inplace hint
enum LabelIdx {
    L_ACTIVE = 0, L_EXPORT_TITLE, L_EXPORT_FILE, L_IMPORT_TITLE, L_IMPORT_DISTRO, L_IMPORT_LOC, L_IMPORT_FILE,
    L_IMPORT_VERSION, L_INPLACE_TITLE, L_INPLACE_DISTRO, L_INPLACE_FILE, L_MANAGE_TITLE, L_MANAGE_LOC,
    L_MANAGE_USER, L_MANAGE_SPARSE, L_MANAGE_RESIZE, L_HINT_FALLBACK, L_HINT_COMPACT, L_HINT_INPLACE, L_COUNT
};

HWND s_labels[L_COUNT]{};
HWND s_active = nullptr;
HWND s_exp_file = nullptr;
HWND s_exp_browse = nullptr;
HWND s_exp_vhd = nullptr;
HWND s_exp_btn = nullptr;
HWND s_imp_distro = nullptr;
HWND s_imp_loc = nullptr;
HWND s_imp_loc_browse = nullptr;
HWND s_imp_file = nullptr;
HWND s_imp_file_browse = nullptr;
HWND s_imp_vhd = nullptr;
HWND s_imp_version = nullptr;
HWND s_imp_btn = nullptr;
HWND s_inp_distro = nullptr;
HWND s_inp_file = nullptr;
HWND s_inp_file_browse = nullptr;
HWND s_inp_btn = nullptr;
HWND s_mng_loc = nullptr;
HWND s_mng_loc_browse = nullptr;
HWND s_mng_move_btn = nullptr;
HWND s_mng_user = nullptr;
HWND s_mng_user_btn = nullptr;
HWND s_mng_sparse = nullptr;
HWND s_mng_sparse_btn = nullptr;
HWND s_mng_resize = nullptr;
HWND s_mng_resize_btn = nullptr;
HWND s_mng_compact = nullptr;

std::string active_distro()
{
    return text::trim(combo_text(s_active));
}

void update_preview_export()
{
    wsl::ExportOptions o;
    o.distribution = active_distro();
    o.file_name = text::trim(get_text(s_exp_file));
    o.vhd = is_checked(s_exp_vhd);
    if (!o.distribution.empty() && !o.file_name.empty()) {
        set_preview(wsl::export_distro(o).to_string("wsl.exe"));
    }
}

void update_preview_import()
{
    wsl::ImportOptions o;
    o.distribution = text::trim(get_text(s_imp_distro));
    o.install_location = text::trim(get_text(s_imp_loc));
    o.file_name = text::trim(get_text(s_imp_file));
    int idx = combo_selected(s_imp_version);
    o.version = idx == 1 ? 1 : (idx == 2 ? 2 : 0);
    o.vhd = is_checked(s_imp_vhd);
    if (!o.distribution.empty() && !o.install_location.empty() && !o.file_name.empty()) {
        set_preview(wsl::import_distro(o).to_string("wsl.exe"));
    }
}

void update_preview_inplace()
{
    std::string d = text::trim(get_text(s_inp_distro));
    std::string f = text::trim(get_text(s_inp_file));
    if (!d.empty() && !f.empty()) {
        set_preview(wsl::import_in_place(d, f).to_string("wsl.exe"));
    }
}

void update_preview_move()
{
    std::string d = active_distro();
    std::string loc = text::trim(get_text(s_mng_loc));
    if (!d.empty() && !loc.empty()) set_preview(wsl::manage_move(d, loc).to_string("wsl.exe"));
}

void update_preview_user()
{
    std::string d = active_distro();
    std::string u = text::trim(get_text(s_mng_user));
    if (!d.empty() && !u.empty()) set_preview(wsl::manage_set_default_user(d, u).to_string("wsl.exe"));
}

void update_preview_sparse()
{
    std::string d = active_distro();
    if (!d.empty()) set_preview(wsl::manage_set_sparse(d, is_checked(s_mng_sparse)).to_string("wsl.exe"));
}

void update_preview_resize()
{
    std::string d = active_distro();
    std::string sz = text::trim(get_text(s_mng_resize));
    if (!d.empty() && !sz.empty()) set_preview(wsl::manage_resize(d, sz).to_string("wsl.exe"));
}

void populate_active()
{
    if (!s_active) return;
    std::string cur = combo_text(s_active);
    combo_reset(s_active);
    for (const wsl::Distro& d : g_app.distros) combo_add(s_active, d.name);
    if (!cur.empty()) {
        combo_set(s_active, cur);
    } else if (!g_app.distros.empty()) {
        std::string def;
        for (const wsl::Distro& d : g_app.distros) {
            if (d.is_default) def = d.name;
        }
        combo_set(s_active, def.empty() ? g_app.distros[0].name : def);
    }
}

void relocalize()
{
    const char* keys[L_COUNT] = {
        "transfer.active_distro", "transfer.export_title", "export.file", "transfer.import_title",
        "import.distro", "import.location", "import.file", "transfer.version_optional", "transfer.inplace_title",
        "inplace.distro", "inplace.file", "transfer.manage_title", "manage.move_location", "manage.default_user",
        "manage.sparse", "manage.resize_size", "dash.move_fallback_hint", "manage.compact_hint", "inplace.hint",
    };
    for (int i = 0; i < L_COUNT; ++i) set_text(s_labels[i], trs(keys[i]));
    set_text(s_exp_browse, trs("btn.browse"));
    set_text(s_exp_vhd, trs("export.vhd"));
    set_text(s_exp_btn, trs("export.button"));
    set_text(s_imp_loc_browse, trs("transfer.browse_folder"));
    set_text(s_imp_file_browse, trs("btn.browse"));
    set_text(s_imp_vhd, trs("import.vhd"));
    set_text(s_imp_btn, trs("import.button"));
    set_text(s_inp_file_browse, trs("btn.browse"));
    set_text(s_inp_btn, trs("inplace.button"));
    set_text(s_mng_loc_browse, trs("transfer.browse_folder"));
    set_text(s_mng_move_btn, trs("manage.move_btn"));
    set_text(s_mng_user_btn, trs("manage.set_user_btn"));
    set_text(s_mng_sparse_btn, trs("manage.sparse_btn"));
    set_text(s_mng_resize_btn, trs("manage.resize_btn"));
    set_text(s_mng_compact, trs("manage.compact_btn"));
    combo_reset(s_imp_version);
    combo_add(s_imp_version, trs("install.version_default"));
    combo_add(s_imp_version, "1");
    combo_add(s_imp_version, "2");
    combo_set_index(s_imp_version, 0);
    populate_active();
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_TRANSFER];
    int W = area.right - area.left;
    int x = area.left;
    int y = area.top;
    int gap = fl::scale_px(10);
    int pad = fl::scale_px(14);
    const int sec_h = fl::scale_px(22);
    const int row_h = fl::scale_px(28);
    const int fh = fl::scale_px(27);
    const int lbl_w = fl::scale_px(92);

    // Shared active distro row
    MoveWindow(s_labels[L_ACTIVE], x, y + fl::scale_px(4), fl::scale_px(140), fl::scale_px(20), TRUE);
    MoveWindow(s_active, x + fl::scale_px(146), y, fl::scale_px(260), fl::scale_px(200), TRUE);
    y += fl::scale_px(34);

    int col_gap = fl::scale_px(12);
    int left_w = (W - col_gap) * 56 / 100;
    int rx = x + left_w + col_gap;
    int right_w = W - left_w - col_gap;
    int inner = left_w - pad * 2;
    int fx = x + pad + lbl_w;
    int fw = inner - lbl_w;

    // Export card
    int cy = y;
    int exp_h = fl::scale_px(98);
    fl::host_decor_card(host, x, cy, left_w, exp_h);
    MoveWindow(s_labels[L_EXPORT_TITLE], x + pad, cy + fl::scale_px(6), inner, sec_h, TRUE);
    int ry = cy + fl::scale_px(32);
    MoveWindow(s_labels[L_EXPORT_FILE], x + pad, ry + fl::scale_px(4), lbl_w, fl::scale_px(20), TRUE);
    MoveWindow(s_exp_file, fx, ry, fw - fl::scale_px(66), fh, TRUE);
    MoveWindow(s_exp_browse, fx + fw - fl::scale_px(60), ry, fl::scale_px(60), fh, TRUE);
    ry += fl::scale_px(32);
    MoveWindow(s_exp_vhd, x + pad, ry, fl::scale_px(140), fl::scale_px(26), TRUE);
    MoveWindow(s_exp_btn, x + left_w - pad - fl::scale_px(96), ry, fl::scale_px(96), fl::scale_px(28), TRUE);

    // Import card
    cy += exp_h + gap;
    int imp_h = fl::scale_px(162);
    fl::host_decor_card(host, x, cy, left_w, imp_h);
    MoveWindow(s_labels[L_IMPORT_TITLE], x + pad, cy + fl::scale_px(6), inner, sec_h, TRUE);
    ry = cy + fl::scale_px(32);
    int brow = fl::scale_px(60);
    MoveWindow(s_labels[L_IMPORT_DISTRO], x + pad, ry + fl::scale_px(4), lbl_w, fl::scale_px(20), TRUE);
    MoveWindow(s_imp_distro, fx, ry, fw, fh, TRUE);
    ry += row_h;
    MoveWindow(s_labels[L_IMPORT_LOC], x + pad, ry + fl::scale_px(4), lbl_w, fl::scale_px(20), TRUE);
    MoveWindow(s_imp_loc, fx, ry, fw - brow - fl::scale_px(4), fh, TRUE);
    MoveWindow(s_imp_loc_browse, fx + fw - brow, ry, brow, fh, TRUE);
    ry += row_h;
    MoveWindow(s_labels[L_IMPORT_FILE], x + pad, ry + fl::scale_px(4), lbl_w, fl::scale_px(20), TRUE);
    MoveWindow(s_imp_file, fx, ry, fw - brow - fl::scale_px(4), fh, TRUE);
    MoveWindow(s_imp_file_browse, fx + fw - brow, ry, brow, fh, TRUE);
    ry += row_h;
    MoveWindow(s_labels[L_IMPORT_VERSION], x + pad, ry + fl::scale_px(4), lbl_w, fl::scale_px(20), TRUE);
    MoveWindow(s_imp_version, fx, ry, fl::scale_px(76), fl::scale_px(200), TRUE);
    MoveWindow(s_imp_vhd, fx + fl::scale_px(80), ry, fl::scale_px(74), fl::scale_px(26), TRUE);
    MoveWindow(s_imp_btn, x + left_w - pad - fl::scale_px(86), ry, fl::scale_px(86), fl::scale_px(28), TRUE);

    // In-place card
    cy += imp_h + gap;
    int inp_h = fl::scale_px(108);
    fl::host_decor_card(host, x, cy, left_w, inp_h);
    MoveWindow(s_labels[L_INPLACE_TITLE], x + pad, cy + fl::scale_px(6), inner, sec_h, TRUE);
    ry = cy + fl::scale_px(32);
    int half = (inner - fl::scale_px(4)) / 2;
    MoveWindow(s_inp_distro, x + pad, ry, half - fl::scale_px(4), fh, TRUE);
    MoveWindow(s_inp_file, x + pad + half, ry, inner - half - brow - fl::scale_px(4), fh, TRUE);
    MoveWindow(s_inp_file_browse, x + pad + inner - brow, ry, brow, fh, TRUE);
    ry += fl::scale_px(32);
    MoveWindow(s_inp_btn, x + pad, ry, fl::scale_px(118), fl::scale_px(28), TRUE);
    MoveWindow(s_labels[L_HINT_INPLACE], x + pad + fl::scale_px(126), ry + fl::scale_px(4), inner - fl::scale_px(126),
               fl::scale_px(38), TRUE);

    // Manage card (right column)
    int ry2 = y;
    int avail_h = area.bottom - ry2;
    int mng_h = fl::scale_px(368);
    if (avail_h > mng_h) mng_h = avail_h;
    fl::host_decor_card(host, rx, ry2, right_w, mng_h);
    int rpad = pad;
    int rinner = right_w - rpad * 2;
    int rlbl = fl::scale_px(96);
    int rfx = rx + rpad + rlbl;
    int rfw = rinner - rlbl;
    MoveWindow(s_labels[L_MANAGE_TITLE], rx + rpad, ry2 + fl::scale_px(6), rinner, sec_h, TRUE);
    int m = ry2 + fl::scale_px(32);
    MoveWindow(s_labels[L_MANAGE_LOC], rx + rpad, m + fl::scale_px(4), rlbl, fl::scale_px(20), TRUE);
    MoveWindow(s_mng_loc, rfx, m, rfw - brow - fl::scale_px(4), fh, TRUE);
    MoveWindow(s_mng_loc_browse, rfx + rfw - brow, m, brow, fh, TRUE);
    m += row_h + fl::scale_px(2);
    MoveWindow(s_mng_move_btn, rfx, m, fl::scale_px(110), fl::scale_px(28), TRUE);
    m += fl::scale_px(32);
    MoveWindow(s_labels[L_MANAGE_USER], rx + rpad, m + fl::scale_px(4), rlbl, fl::scale_px(20), TRUE);
    MoveWindow(s_mng_user, rfx, m, rfw - fl::scale_px(106), fh, TRUE);
    MoveWindow(s_mng_user_btn, rx + right_w - rpad - fl::scale_px(100), m, fl::scale_px(100), fl::scale_px(28), TRUE);
    m += fl::scale_px(32);
    MoveWindow(s_labels[L_MANAGE_SPARSE], rx + rpad, m + fl::scale_px(4), rlbl, fl::scale_px(20), TRUE);
    int sparse_btn_w = fl::scale_px(96);
    int sparse_toggle_w = rfw - sparse_btn_w - fl::scale_px(6);
    if (sparse_toggle_w < fl::scale_px(58)) sparse_toggle_w = fl::scale_px(58);
    MoveWindow(s_mng_sparse, rfx, m, sparse_toggle_w, fl::scale_px(26), TRUE);
    MoveWindow(s_mng_sparse_btn, rx + right_w - rpad - sparse_btn_w, m, sparse_btn_w, fl::scale_px(28), TRUE);
    m += fl::scale_px(32);
    MoveWindow(s_labels[L_MANAGE_RESIZE], rx + rpad, m + fl::scale_px(4), rlbl, fl::scale_px(20), TRUE);
    MoveWindow(s_mng_resize, rfx, m, rfw - fl::scale_px(106), fh, TRUE);
    MoveWindow(s_mng_resize_btn, rx + right_w - rpad - fl::scale_px(100), m, fl::scale_px(100), fl::scale_px(28), TRUE);
    m += fl::scale_px(34);
    MoveWindow(s_mng_compact, rx + rpad, m, fl::scale_px(168), fl::scale_px(30), TRUE);
    m += fl::scale_px(36);
    MoveWindow(s_labels[L_HINT_COMPACT], rx + rpad, m, rinner, fl::scale_px(38), TRUE);
    m += fl::scale_px(42);
    MoveWindow(s_labels[L_HINT_FALLBACK], rx + rpad, m, rinner, fl::scale_px(54), TRUE);
}

std::string vhd_path_for_distro(const wsl::Distro* d)
{
    if (d && !d->disk_path.empty()) return d->disk_path;
    std::string file;
    if (open_file_dialog(g_app.hwnd, trs("filter.vhd"), trs("manage.compact_btn"), &file)) return file;
    return std::string();
}

const wsl::Distro* find_distro(const std::string& name)
{
    for (const wsl::Distro& d : g_app.distros) {
        if (d.name == name) return &d;
    }
    return nullptr;
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (code == BN_CLICKED) {
        switch (id) {
        case ID_T_EXP_BROWSE: {
            std::string file;
            std::string dn = active_distro();
            std::string defname = dn.empty() ? "distro.tar" : dn + ".tar";
            if (save_file_dialog(g_app.hwnd, trs("filter.archives"), trs("export.dialog_title"), defname, "tar", &file)) {
                set_text(s_exp_file, file);
                update_preview_export();
            }
            return true;
        }
        case ID_T_EXP_BTN: {
            wsl::ExportOptions o;
            o.distribution = active_distro();
            o.file_name = text::trim(get_text(s_exp_file));
            o.vhd = is_checked(s_exp_vhd);
            if (o.distribution.empty()) { set_status(trs("err.need_distro")); return true; }
            if (o.file_name.empty()) { set_status(trs("err.need_file")); return true; }
            wsl::Command cmd = wsl::export_distro(o);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd, nullptr, true, false);
            return true;
        }
        case ID_T_IMP_LOC_BROWSE: {
            std::string dir;
            if (browse_folder(g_app.hwnd, trs("transfer.browse_folder"), &dir)) set_text(s_imp_loc, dir);
            return true;
        }
        case ID_T_IMP_FILE_BROWSE: {
            std::string file;
            if (open_file_dialog(g_app.hwnd, trs("filter.archives"), trs("import.dialog_title"), &file)) {
                set_text(s_imp_file, file);
                if (text::trim(get_text(s_imp_distro)).empty()) set_text(s_imp_distro, templates::suggest_distro_name(file));
                if (text::trim(get_text(s_imp_loc)).empty()) {
                    std::string dn = text::trim(get_text(s_imp_distro));
                    if (!dn.empty()) set_text(s_imp_loc, g_app.settings.install_dir + "\\" + dn);
                }
                update_preview_import();
            }
            return true;
        }
        case ID_T_IMP_BTN: {
            wsl::ImportOptions o;
            o.distribution = text::trim(get_text(s_imp_distro));
            o.install_location = text::trim(get_text(s_imp_loc));
            o.file_name = text::trim(get_text(s_imp_file));
            int idx = combo_selected(s_imp_version);
            o.version = idx == 1 ? 1 : (idx == 2 ? 2 : 0);
            o.vhd = is_checked(s_imp_vhd);
            if (!wsl::is_valid_distro_name(o.distribution)) { set_status(trs("err.invalid_distro_name")); return true; }
            if (o.install_location.empty()) { set_status(trs("err.need_location")); return true; }
            if (o.file_name.empty()) { set_status(trs("err.need_file")); return true; }
            wsl::Command cmd = wsl::import_distro(o);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd);
            return true;
        }
        case ID_T_INP_FILE_BROWSE: {
            std::string file;
            if (open_file_dialog(g_app.hwnd, trs("filter.vhd"), trs("inplace.file"), &file)) {
                set_text(s_inp_file, file);
                if (text::trim(get_text(s_inp_distro)).empty()) set_text(s_inp_distro, templates::suggest_distro_name(file));
                update_preview_inplace();
            }
            return true;
        }
        case ID_T_INP_BTN: {
            std::string d = text::trim(get_text(s_inp_distro));
            std::string f = text::trim(get_text(s_inp_file));
            if (!wsl::is_valid_distro_name(d)) { set_status(trs("err.invalid_distro_name")); return true; }
            if (f.empty()) { set_status(trs("err.need_file")); return true; }
            wsl::Command cmd = wsl::import_in_place(d, f);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd);
            return true;
        }
        case ID_T_MNG_LOC_BROWSE: {
            std::string dir;
            if (browse_folder(g_app.hwnd, trs("transfer.browse_folder"), &dir)) {
                set_text(s_mng_loc, dir);
                update_preview_move();
            }
            return true;
        }
        case ID_T_MNG_MOVE_BTN: {
            std::string d = active_distro();
            std::string loc = text::trim(get_text(s_mng_loc));
            if (d.empty()) { set_status(trs("err.need_distro")); return true; }
            if (loc.empty()) { set_status(trs("err.need_location")); return true; }
            if (!g_app.settings.confirm_destructive ||
                confirm_box(g_app.hwnd, trf("transfer.move_confirm_msg", {d, loc}), trs("transfer.move_confirm_title"))) {
                wsl::Command cmd = wsl::manage_move(d, loc);
                set_preview(cmd.to_string("wsl.exe"));
                run_wsl_async(cmd, [](const proc::ProcessResult& r) {
                    if (!r.started || r.exit_code != 0) log_append(trs("dash.move_fallback_hint"));
                });
            }
            return true;
        }
        case ID_T_MNG_USER_BTN: {
            std::string d = active_distro();
            std::string u = text::trim(get_text(s_mng_user));
            if (d.empty()) { set_status(trs("err.need_distro")); return true; }
            if (u.empty()) { set_status(trs("err.invalid_value")); return true; }
            wsl::Command cmd = wsl::manage_set_default_user(d, u);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd);
            return true;
        }
        case ID_T_MNG_SPARSE_BTN: {
            std::string d = active_distro();
            if (d.empty()) { set_status(trs("err.need_distro")); return true; }
            wsl::Command cmd = wsl::manage_set_sparse(d, is_checked(s_mng_sparse));
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd);
            return true;
        }
        case ID_T_MNG_RESIZE_BTN: {
            std::string d = active_distro();
            std::string sz = text::trim(get_text(s_mng_resize));
            if (d.empty()) { set_status(trs("err.need_distro")); return true; }
            if (!wsl::is_valid_size_string(sz)) { set_status(trs("err.invalid_size")); return true; }
            wsl::Command cmd = wsl::manage_resize(d, sz);
            set_preview(cmd.to_string("wsl.exe"));
            run_wsl_async(cmd);
            return true;
        }
        case ID_T_MNG_COMPACT: {
            std::string d = active_distro();
            const wsl::Distro* info = find_distro(d);
            std::string vhd = vhd_path_for_distro(info);
            if (vhd.empty()) { set_status(trs("err.need_file")); return true; }
            std::string script = tray::build_compact_script(vhd);
            std::string script_path = narrow(g_app.tempDir) + "wsl-gui-manager-compact.ps1";
            std::ofstream out(fs::u8path(script_path), std::ios::binary | std::ios::trunc);
            if (!out) { set_status(trs("err.write_failed")); return true; }
            out << "\xEF\xBB\xBF" << script;
            out.close();
            log_append(trf("manage.compact_saved", {script_path}));
            set_preview("powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + script_path + "\"");
            std::wstring params = L"-NoProfile -ExecutionPolicy Bypass -File \"" + widen(script_path) + L"\"";
            HINSTANCE r = ShellExecuteW(g_app.hwnd, L"runas", L"powershell.exe", params.c_str(), nullptr, SW_SHOWNORMAL);
            if (reinterpret_cast<INT_PTR>(r) <= 32) {
                set_status(trs("status.need_admin"));
            }
            return true;
        }
        case ID_T_EXP_VHD:
            update_preview_export();
            return true;
        case ID_T_IMP_VHD:
            update_preview_import();
            return true;
        case ID_T_MNG_SPARSE:
            update_preview_sparse();
            return true;
        default:
            break;
        }
    }
    // Field edits
    if (id == ID_T_ACTIVE && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE)) {
        update_preview_export();
        update_preview_move();
        return true;
    }
    if (id == ID_T_EXP_FILE && code == EN_CHANGE) { update_preview_export(); return true; }
    if ((id == ID_T_IMP_DISTRO || id == ID_T_IMP_LOC || id == ID_T_IMP_FILE) && code == EN_CHANGE) {
        update_preview_import();
        return true;
    }
    if (id == ID_T_IMP_VERSION && code == CBN_SELCHANGE) { update_preview_import(); return true; }
    if ((id == ID_T_INP_DISTRO || id == ID_T_INP_FILE) && code == EN_CHANGE) { update_preview_inplace(); return true; }
    if (id == ID_T_MNG_LOC && code == EN_CHANGE) { update_preview_move(); return true; }
    if (id == ID_T_MNG_USER && code == EN_CHANGE) { update_preview_user(); return true; }
    if (id == ID_T_MNG_RESIZE && code == EN_CHANGE) { update_preview_resize(); return true; }
    return id >= ID_T_ACTIVE && id <= ID_T_LBL_BASE + 30;
}

} // namespace

void transfer_create()
{
    HWND parent = g_app.hwnd;
    for (int i = 0; i < L_COUNT; ++i) {
        const bool section = (i == L_EXPORT_TITLE || i == L_IMPORT_TITLE || i == L_INPLACE_TITLE || i == L_MANAGE_TITLE);
        const bool hint = (i == L_HINT_FALLBACK || i == L_HINT_COMPACT || i == L_HINT_INPLACE);
        if (section) s_labels[i] = make_section(parent, ID_T_LBL_BASE + i, "");
        else if (hint) s_labels[i] = make_caption(parent, ID_T_LBL_BASE + i, "");
        else s_labels[i] = make_static(parent, ID_T_LBL_BASE + i, "");
    }
    s_active = make_combo(parent, ID_T_ACTIVE, false);
    s_exp_file = make_edit(parent, ID_T_EXP_FILE);
    s_exp_browse = make_button_style(parent, ID_T_EXP_BROWSE, "", fl::BtnStyle::Secondary);
    s_exp_vhd = make_check(parent, ID_T_EXP_VHD, "");
    s_exp_btn = make_button_style(parent, ID_T_EXP_BTN, "", fl::BtnStyle::Primary);
    s_imp_distro = make_edit(parent, ID_T_IMP_DISTRO);
    s_imp_loc = make_edit(parent, ID_T_IMP_LOC);
    s_imp_loc_browse = make_button_style(parent, ID_T_IMP_LOC_BROWSE, "", fl::BtnStyle::Secondary);
    s_imp_file = make_edit(parent, ID_T_IMP_FILE);
    s_imp_file_browse = make_button_style(parent, ID_T_IMP_FILE_BROWSE, "", fl::BtnStyle::Secondary);
    s_imp_vhd = make_check(parent, ID_T_IMP_VHD, "");
    s_imp_version = make_combo(parent, ID_T_IMP_VERSION, false);
    s_imp_btn = make_button_style(parent, ID_T_IMP_BTN, "", fl::BtnStyle::Primary);
    s_inp_distro = make_edit(parent, ID_T_INP_DISTRO);
    s_inp_file = make_edit(parent, ID_T_INP_FILE);
    s_inp_file_browse = make_button_style(parent, ID_T_INP_FILE_BROWSE, "", fl::BtnStyle::Secondary);
    s_inp_btn = make_button_style(parent, ID_T_INP_BTN, "", fl::BtnStyle::Primary);
    s_mng_loc = make_edit(parent, ID_T_MNG_LOC);
    s_mng_loc_browse = make_button_style(parent, ID_T_MNG_LOC_BROWSE, "", fl::BtnStyle::Secondary);
    s_mng_move_btn = make_button_style(parent, ID_T_MNG_MOVE_BTN, "", fl::BtnStyle::Primary);
    s_mng_user = make_edit(parent, ID_T_MNG_USER);
    s_mng_user_btn = make_button_style(parent, ID_T_MNG_USER_BTN, "", fl::BtnStyle::Secondary);
    s_mng_sparse = make_check(parent, ID_T_MNG_SPARSE, "");
    s_mng_sparse_btn = make_button_style(parent, ID_T_MNG_SPARSE_BTN, "", fl::BtnStyle::Secondary);
    s_mng_resize = make_edit(parent, ID_T_MNG_RESIZE);
    s_mng_resize_btn = make_button_style(parent, ID_T_MNG_RESIZE_BTN, "", fl::BtnStyle::Secondary);
    s_mng_compact = make_button_style(parent, ID_T_MNG_COMPACT, "", fl::BtnStyle::Danger);

    g_page_hooks[PAGE_TRANSFER].layout = layout;
    g_page_hooks[PAGE_TRANSFER].relocalize = relocalize;
    g_page_hooks[PAGE_TRANSFER].on_distros = populate_active;
    g_page_hooks[PAGE_TRANSFER].command = handle_command;

    relocalize();
}

void transfer_prefill_import(const std::string& distro, const std::string& file_path, bool vhd)
{
    if (!s_imp_distro) return;
    set_text(s_imp_distro, distro);
    set_text(s_imp_file, file_path);
    if (text::trim(get_text(s_imp_loc)).empty()) {
        set_text(s_imp_loc, g_app.settings.install_dir + "\\" + distro);
    }
    set_checked(s_imp_vhd, vhd);
    update_preview_import();
    switch_page(PAGE_TRANSFER);
    std::string fname = file_path;
    size_t pos = fname.find_last_of("\\/");
    if (pos != std::string::npos) fname = fname.substr(pos + 1);
    set_status(trf("status.template_loaded", {fname, trs("tab.transfer")}));
}

void transfer_prefill_inplace(const std::string& distro, const std::string& file_path)
{
    if (!s_inp_distro) return;
    set_text(s_inp_distro, distro);
    set_text(s_inp_file, file_path);
    update_preview_inplace();
    switch_page(PAGE_TRANSFER);
    std::string fname = file_path;
    size_t pos = fname.find_last_of("\\/");
    if (pos != std::string::npos) fname = fname.substr(pos + 1);
    set_status(trf("status.template_loaded", {fname, trs("tab.transfer")}));
}
