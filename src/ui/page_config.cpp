// WSL GUI Manager - Configuration editor (.wslconfig and wsl.conf)
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace {

enum {
    ID_C_KIND = 1501,
    ID_C_DISTRO = 1502,
    ID_C_LOAD = 1503,
    ID_C_SAVE = 1504,
    ID_C_PATH = 1505,
    ID_C_LIST = 1506,
    ID_C_VALUE_LABEL = 1507,
    ID_C_VALUE = 1508,
    ID_C_APPLY = 1509,
    ID_C_RESET = 1510,
    ID_C_RAW_LABEL = 1511,
    ID_C_RAW = 1512,
    ID_C_INFO = 1513,
    ID_C_HINT = 1514,
    ID_C_KIND_LABEL = 1515,
    ID_C_DISTRO_LABEL = 1516,
};

HWND s_kind = nullptr;
HWND s_distro = nullptr;
HWND s_load = nullptr;
HWND s_save = nullptr;
HWND s_path_label = nullptr;
HWND s_list = nullptr;
HWND s_value_label = nullptr;
HWND s_value = nullptr;
HWND s_apply = nullptr;
HWND s_reset = nullptr;
HWND s_raw_label = nullptr;
HWND s_raw = nullptr;
HWND s_info = nullptr;
HWND s_hint = nullptr;
HWND s_cfg_kind_label = nullptr;
HWND s_distro_label = nullptr;

config::IniDoc s_doc;
config::ConfigKind s_cfg_kind = config::ConfigKind::WslConfig;
bool s_loaded = false;
int s_sel_def = -1;
int s_load_gen = 0;
std::string s_current_path;

std::string def_value_display(const config::KeyDef& def)
{
    return s_doc.get(def.section, def.key);
}

void set_info(const std::string& text)
{
    set_text(s_info, text);
    if (g_app.currentPage == PAGE_CONFIG) layout_current_page();
}

void update_path_label()
{
    if (s_current_path.empty()) {
        set_text(s_path_label, "");
    } else {
        set_text(s_path_label, trf("config.path_label", {s_current_path}));
    }
}

void refresh_raw()
{
    set_text(s_raw, s_doc.serialize());
}

void populate_keys()
{
    if (!s_list) return;
    lv_clear(s_list);
    const auto& defs = config::key_defs(s_cfg_kind);
    for (size_t i = 0; i < defs.size(); ++i) {
        const config::KeyDef& def = defs[i];
        std::string val = def_value_display(def);
        std::string display_val = val.empty() ? trs("config.unset") : val;
        std::string def_text = def.default_value[0] ? def.default_value : "-";
        std::string desc = trs(def.desc_key) + " | " + trf("config.default_prefix", {def_text});
        if (def.windows11_only) {
            desc += " | " + trs("config.win11_only");
        }
        lv_add_row(s_list, {def.section, def.key, display_val, desc}, static_cast<LPARAM>(i));
    }
    if (s_sel_def >= 0 && static_cast<size_t>(s_sel_def) < defs.size()) {
        ListView_SetItemState(s_list, s_sel_def, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        lv_ensure_visible(s_list, s_sel_def);
    } else {
        s_sel_def = -1;
        set_text(s_value, "");
    }
}

void refresh_view()
{
    populate_keys();
    refresh_raw();
    update_path_label();
}

const config::KeyDef* selected_def()
{
    if (s_sel_def < 0) return nullptr;
    const auto& defs = config::key_defs(s_cfg_kind);
    if (static_cast<size_t>(s_sel_def) >= defs.size()) return nullptr;
    return &defs[static_cast<size_t>(s_sel_def)];
}

void on_selection_changed()
{
    int row = lv_selected(s_list);
    if (row < 0) return;
    s_sel_def = row;
    const config::KeyDef* def = selected_def();
    if (!def) return;
    set_text(s_value, s_doc.get(def->section, def->key));
    enable_ctrl(s_apply, true);
    enable_ctrl(s_reset, s_doc.has(def->section, def->key));
}

void load_config()
{
    ++s_load_gen;
    int gen = s_load_gen;
    s_sel_def = -1;
    s_loaded = false;
    int kidx = combo_selected(s_kind);
    s_cfg_kind = kidx == 1 ? config::ConfigKind::WslConf : config::ConfigKind::WslConfig;
    if (s_cfg_kind == config::ConfigKind::WslConfig) {
        std::string path = narrow(g_app.userHome) + "\\.wslconfig";
        s_current_path = path;
        std::ifstream in(fs::u8path(path), std::ios::binary);
        if (in) {
            std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            s_doc = config::IniDoc::parse(content);
            set_info(trs("config.loaded"));
        } else {
            s_doc = config::IniDoc();
            set_info(trs("config.not_found"));
        }
        s_loaded = true;
        refresh_view();
    } else {
        std::string distro = text::trim(combo_text(s_distro));
        if (distro.empty()) {
            set_info(trs("config.need_distro"));
            s_current_path.clear();
            s_doc = config::IniDoc();
            refresh_view();
            return;
        }
        s_current_path = "\\\\wsl.localhost\\" + distro + "\\etc\\wsl.conf";
        update_path_label();
        wsl::RunOptions r;
        r.distribution = distro;
        r.user = "root";
        r.exec = true;
        r.command = {"cat", "/etc/wsl.conf"};
        wsl::Command cmd = wsl::run(r);
        std::string exec = cmd.to_string(narrow(g_app.wslExe));
        set_info(trs("status.loading"));
        run_command_async(exec, "cat /etc/wsl.conf", [gen](const proc::ProcessResult& res) {
            if (gen != s_load_gen) return;
            if (res.started && !res.timed_out && res.exit_code == 0) {
                std::string content = text::decode_console(res.output);
                s_doc = config::IniDoc::parse(content);
                set_info(trs("config.loaded"));
            } else {
                s_doc = config::IniDoc();
                set_info(trs("config.not_found"));
            }
            s_loaded = true;
            refresh_view();
        }, false);
    }
}

void apply_value()
{
    const config::KeyDef* def = selected_def();
    if (!def) {
        set_info(trs("status.no_selection"));
        return;
    }
    std::string raw = text::trim(get_text(s_value));
    if (raw.empty()) {
        s_doc.remove(def->section, def->key);
        set_info(trs("status.saved"));
        refresh_view();
        return;
    }
    std::string err = config::validate_value(s_cfg_kind, def->section, def->key, raw);
    if (!err.empty()) {
        set_info(trf("config.validation_failed", {validate_config_error_text(err, def)}));
        return;
    }
    std::string norm = config::normalize_value(s_cfg_kind, def->section, def->key, raw);
    s_doc.set(def->section, def->key, norm);
    set_info(trs("config.validation_ok"));
    refresh_view();
}

void reset_key()
{
    const config::KeyDef* def = selected_def();
    if (!def) return;
    s_doc.remove(def->section, def->key);
    set_info(trs("status.saved"));
    refresh_view();
}

void save_config()
{
    std::string doc_err = config::validate_doc(s_cfg_kind, s_doc);
    if (!doc_err.empty()) {
        set_info(trf("config.validation_failed", {doc_err}));
        set_status(trf("config.validation_failed", {doc_err}));
        return;
    }
    std::string content = s_doc.serialize();
    if (s_cfg_kind == config::ConfigKind::WslConfig) {
        std::string path = narrow(g_app.userHome) + "\\.wslconfig";
        std::error_code ec;
        if (fs::exists(fs::u8path(path), ec)) {
            fs::copy_file(fs::u8path(path), fs::u8path(path + ".bak"), fs::copy_options::overwrite_existing, ec);
            if (!ec) log_append(trf("status.backup_created", {path + ".bak"}));
        }
        std::ofstream out(fs::u8path(path), std::ios::binary | std::ios::trunc);
        if (!out) {
            set_status(trf("config.write_error", {path}));
            set_info(trf("config.write_error", {path}));
            return;
        }
        out << content;
        out.flush();
        if (!out.good()) {
            set_status(trf("config.write_error", {path}));
            return;
        }
        set_status(trs("status.saved"));
        set_info(trs("config.restart_hint"));
        log_append(trs("config.restart_hint"));
        s_loaded = true;
        return;
    }

    // wsl.conf: write to a temp file then copy into the distribution as root.
    std::string distro = text::trim(combo_text(s_distro));
    if (distro.empty()) {
        set_status(trs("err.need_distro"));
        set_info(trs("config.need_distro"));
        return;
    }
    std::string temp_path = narrow(g_app.tempDir) + "wsl-gui-manager-wsl.conf";
    {
        std::ofstream out(fs::u8path(temp_path), std::ios::binary | std::ios::trunc);
        if (!out) {
            set_status(trf("config.write_error", {temp_path}));
            return;
        }
        out << content;
        out.flush();
        if (!out.good()) {
            set_status(trf("config.write_error", {temp_path}));
            return;
        }
    }

    // 1) backup existing /etc/wsl.conf (ignore failure when absent)
    wsl::RunOptions backup;
    backup.distribution = distro;
    backup.user = "root";
    backup.exec = true;
    backup.command = {"cp", "/etc/wsl.conf", "/etc/wsl.conf.bak"};
    wsl::Command backup_cmd = wsl::run(backup);
    run_command_async(backup_cmd.to_string(narrow(g_app.wslExe)), "backup /etc/wsl.conf", [distro, temp_path](const proc::ProcessResult&) {
        // 2) translate the temp path with wslpath
        wsl::RunOptions rp;
        rp.distribution = distro;
        rp.exec = true;
        rp.command = {"wslpath", "-a", temp_path};
        wsl::Command rp_cmd = wsl::run(rp);
        run_command_async(rp_cmd.to_string(narrow(g_app.wslExe)), "wslpath", [distro, rp_cmd](const proc::ProcessResult& res2) {
            (void)rp_cmd;
            if (!res2.started || res2.timed_out || res2.exit_code != 0) {
                set_status(trf("config.write_error", {"wslpath"}));
                return;
            }
            std::string wsl_path = text::trim(text::decode_console(res2.output));
            if (wsl_path.empty()) {
                set_status(trf("config.write_error", {"wslpath"}));
                return;
            }
            // 3) copy into /etc/wsl.conf as root
            wsl::RunOptions cp;
            cp.distribution = distro;
            cp.user = "root";
            cp.exec = true;
            cp.command = {"cp", wsl_path, "/etc/wsl.conf"};
            wsl::Command cp_cmd = wsl::run(cp);
            run_command_async(cp_cmd.to_string(narrow(g_app.wslExe)), "cp /etc/wsl.conf", [](const proc::ProcessResult& res3) {
                if (res3.started && !res3.timed_out && res3.exit_code == 0) {
                    set_status(trs("status.saved"));
                    set_info(trs("config.loaded"));
                    log_append(trs("config.restart_hint"));
                } else {
                    set_status(trf("config.write_error", {"/etc/wsl.conf"}));
                }
            }, true);
        }, false);
    }, true);
}

void populate_distros()
{
    if (!s_distro) return;
    std::string cur = combo_text(s_distro);
    combo_reset(s_distro);
    for (const wsl::Distro& d : g_app.distros) combo_add(s_distro, d.name);
    if (!cur.empty()) {
        combo_set(s_distro, cur);
    } else if (!g_app.distros.empty()) {
        std::string def;
        for (const wsl::Distro& d : g_app.distros) {
            if (d.is_default) def = d.name;
        }
        combo_set(s_distro, def.empty() ? g_app.distros[0].name : def);
    }
}

void relocalize()
{
    set_text(s_cfg_kind_label, trs("config.kind"));
    set_text(s_distro_label, trs("config.distro"));
    set_text(s_load, trs("config.load_btn"));
    set_text(s_save, trs("config.save_btn"));
    set_text(s_value_label, trs("config.value_edit_label"));
    set_text(s_apply, trs("config.apply_value"));
    set_text(s_reset, trs("config.reset_key"));
    set_text(s_raw_label, trs("config.raw_preview"));
    set_text(s_hint, trs("config.hint"));
    SendMessageW(s_value, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("config.edit_value")).c_str()));

    int cur_kind = combo_selected(s_kind);
    combo_reset(s_kind);
    combo_add(s_kind, trs("config.kind_wslconfig"));
    combo_add(s_kind, trs("config.kind_wslconf"));
    combo_set_index(s_kind, cur_kind < 0 ? 0 : cur_kind);
    s_cfg_kind = (cur_kind == 1) ? config::ConfigKind::WslConf : config::ConfigKind::WslConfig;

    lv_set_columns(s_list, {
        {trs("config.col.section"), 110},
        {trs("config.col.key"), 190},
        {trs("config.col.value"), 140},
        {trs("config.col.description"), 480},
    });
    populate_distros();
    populate_keys();
    update_path_label();
    (void)s_loaded;
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_CONFIG];
    int x = area.left;
    int y = area.top;
    int W = area.right - area.left;
    int pad = fl::scale_px(14);
    int field_h = ui_field_h();
    int cap_h = fl::line_height_kind(fl::FK_CAPTION) + fl::scale_px(2);

    // Card 1: toolbar (kind, distro, load, save), wrapping to two rows if needed
    int lw_kind = text_w_for(s_cfg_kind_label, get_text(s_cfg_kind_label)) + fl::scale_px(10);
    if (lw_kind < fl::scale_px(50)) lw_kind = fl::scale_px(50);
    int kind_w = text_w_for(s_kind, trs("config.kind_wslconfig"));
    int kind_w2 = text_w_for(s_kind, trs("config.kind_wslconf"));
    if (kind_w2 > kind_w) kind_w = kind_w2;
    kind_w += fl::scale_px(48);
    if (kind_w < fl::scale_px(140)) kind_w = fl::scale_px(140);
    int lw_distro = text_w_for(s_distro_label, get_text(s_distro_label)) + fl::scale_px(10);
    if (lw_distro < fl::scale_px(40)) lw_distro = fl::scale_px(40);
    int save_w = button_w_fit(s_save, fl::scale_px(76));
    int load_w = button_w_fit(s_load, fl::scale_px(76));
    int min_combo = fl::scale_px(90);
    int need = lw_kind + kind_w + fl::scale_px(10) + lw_distro + min_combo + fl::scale_px(6) + load_w +
               fl::scale_px(6) + save_w;
    bool two_rows = need > W - pad * 2;
    int bar_h = two_rows ? (field_h * 2 + fl::scale_px(16) + fl::scale_px(8)) : (field_h + fl::scale_px(20));
    fl::host_decor_card(host, x, y, W, bar_h);
    int bx = x + pad;
    int cy = y + fl::scale_px(10);
    move_label(s_cfg_kind_label, bx, cy, field_h, lw_kind);
    bx += lw_kind;
    if (two_rows) {
        if (kind_w > W - pad * 2 - lw_kind) kind_w = W - pad * 2 - lw_kind;
        if (kind_w < fl::scale_px(100)) kind_w = fl::scale_px(100);
        MoveWindow(s_kind, bx, cy, kind_w, fl::scale_px(200), TRUE);
        cy += field_h + fl::scale_px(8);
        bx = x + pad;
        move_label(s_distro_label, bx, cy, field_h, lw_distro);
        bx += lw_distro;
    } else {
        if (kind_w > W / 3) kind_w = W / 3;
        MoveWindow(s_kind, bx, cy, kind_w, fl::scale_px(200), TRUE);
        bx += kind_w + fl::scale_px(10);
        move_label(s_distro_label, bx, cy, field_h, lw_distro);
        bx += lw_distro;
    }
    int save_x = x + W - pad - save_w;
    int load_x = save_x - fl::scale_px(6) - load_w;
    int distro_w = load_x - fl::scale_px(6) - bx;
    if (distro_w < fl::scale_px(80)) distro_w = fl::scale_px(80);
    MoveWindow(s_distro, bx, cy, distro_w, fl::scale_px(200), TRUE);
    MoveWindow(s_load, load_x, cy, load_w, field_h, TRUE);
    MoveWindow(s_save, save_x, cy, save_w, field_h, TRUE);

    int py = y + bar_h + fl::scale_px(6);
    MoveWindow(s_path_label, x + fl::scale_px(4), py, W - fl::scale_px(8), cap_h, TRUE);
    py += cap_h + fl::scale_px(2);
    int info_h = wrap_h_for(s_info, W - fl::scale_px(8));
    if (info_h < cap_h) info_h = cap_h;
    MoveWindow(s_info, x + fl::scale_px(4), py, W - fl::scale_px(8), info_h, TRUE);
    py += info_h + fl::scale_px(6);

    int value_h = field_h;
    int mono_line = fl::line_height_kind(fl::FK_MONO_SMALL);
    int raw_edit_h = mono_line * 3 + fl::scale_px(18);
    if (raw_edit_h < fl::scale_px(84)) raw_edit_h = fl::scale_px(84);
    int raw_h = fl::scale_px(6) + cap_h + fl::scale_px(4) + raw_edit_h + fl::scale_px(8);
    int hint_h = wrap_h_for(s_hint, W - fl::scale_px(8));
    int fixed_below = value_h + fl::scale_px(8) + raw_h + fl::scale_px(4) + hint_h + fl::scale_px(8);
    int list_card_h = area.bottom - py - fixed_below;
    if (list_card_h < fl::scale_px(100)) list_card_h = fl::scale_px(100);
    fl::host_decor_card(host, x, py, W, list_card_h);
    int lpad = fl::scale_px(8);
    MoveWindow(s_list, x + lpad, py + lpad, W - lpad * 2, list_card_h - lpad * 2, TRUE);
    py += list_card_h + fl::scale_px(8);

    int lw = text_w_for(s_value_label, get_text(s_value_label)) + fl::scale_px(10);
    if (lw < fl::scale_px(80)) lw = fl::scale_px(80);
    int apply_w = button_w_fit(s_apply, fl::scale_px(76));
    int reset_w = button_w_fit(s_reset, fl::scale_px(76));
    int total_btn = apply_w + fl::scale_px(6) + reset_w;
    if (lw > W - total_btn - fl::scale_px(140)) lw = W - total_btn - fl::scale_px(140);
    if (lw < fl::scale_px(60)) lw = fl::scale_px(60);
    move_label(s_value_label, x + fl::scale_px(4), py, value_h, lw - fl::scale_px(4));
    int vx = x + fl::scale_px(4) + lw;
    int vw = x + W - total_btn - fl::scale_px(8) - vx;
    if (vw < fl::scale_px(70)) vw = fl::scale_px(70);
    MoveWindow(s_value, vx, py, vw, value_h, TRUE);
    MoveWindow(s_apply, x + W - total_btn, py, apply_w, value_h, TRUE);
    MoveWindow(s_reset, x + W - reset_w, py, reset_w, value_h, TRUE);
    py += value_h + fl::scale_px(8);

    fl::host_decor_card(host, x, py, W, raw_h);
    MoveWindow(s_raw_label, x + pad, py + fl::scale_px(6), W - pad * 2, cap_h, TRUE);
    int raw_edit_y = py + fl::scale_px(6) + cap_h + fl::scale_px(4);
    MoveWindow(s_raw, x + pad, raw_edit_y, W - pad * 2, raw_edit_h, TRUE);
    py += raw_h + fl::scale_px(4);
    MoveWindow(s_hint, x + fl::scale_px(4), py, W - fl::scale_px(8), hint_h, TRUE);
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_C_KIND && code == CBN_SELCHANGE) {
        load_config();
        return true;
    }
    if (id == ID_C_DISTRO && code == CBN_SELCHANGE) {
        if (combo_selected(s_kind) == 1) load_config();
        return true;
    }
    if (code == BN_CLICKED) {
        if (id == ID_C_LOAD) { load_config(); return true; }
        if (id == ID_C_SAVE) { save_config(); return true; }
        if (id == ID_C_APPLY) { apply_value(); return true; }
        if (id == ID_C_RESET) { reset_key(); return true; }
    }
    if (id == ID_C_VALUE && code == EN_CHANGE) return true;
    return id >= ID_C_KIND && id <= ID_C_DISTRO_LABEL;
}

bool handle_notify(NMHDR* hdr, LRESULT* result)
{
    if (!hdr || hdr->idFrom != ID_C_LIST) return false;
    if (hdr->code == LVN_ITEMCHANGED) {
        on_selection_changed();
        if (result) *result = 0;
        return true;
    }
    return false;
}

void on_show()
{
    if (!s_loaded) {
        int kidx = combo_selected(s_kind);
        s_cfg_kind = kidx == 1 ? config::ConfigKind::WslConf : config::ConfigKind::WslConfig;
        load_config();
    }
}

} // namespace

void config_create()
{
    HWND parent = g_app.hwnd;
    s_cfg_kind_label = make_static(parent, ID_C_KIND_LABEL, "");
    s_distro_label = make_static(parent, ID_C_DISTRO_LABEL, "");
    s_kind = make_combo(parent, ID_C_KIND, false);
    s_distro = make_combo(parent, ID_C_DISTRO, false);
    s_load = make_button_style(parent, ID_C_LOAD, "", fl::BtnStyle::Secondary);
    s_save = make_button_style(parent, ID_C_SAVE, "", fl::BtnStyle::Primary);
    s_path_label = make_caption(parent, ID_C_PATH, "");
    if (s_path_label) SetWindowLongPtrW(s_path_label, GWL_STYLE, GetWindowLongPtrW(s_path_label, GWL_STYLE) | SS_PATHELLIPSIS);
    s_info = make_caption(parent, ID_C_INFO, "");
    s_list = make_list(parent, ID_C_LIST);
    s_value_label = make_static(parent, ID_C_VALUE_LABEL, "");
    s_value = make_edit(parent, ID_C_VALUE);
    s_apply = make_button_style(parent, ID_C_APPLY, "", fl::BtnStyle::Secondary);
    s_reset = make_button_style(parent, ID_C_RESET, "", fl::BtnStyle::Secondary);
    s_raw_label = make_static(parent, ID_C_RAW_LABEL, "");
    s_raw = make_edit(parent, ID_C_RAW, std::string(), true, true, true);
    s_hint = make_caption(parent, ID_C_HINT, "");

    g_page_hooks[PAGE_CONFIG].layout = layout;
    g_page_hooks[PAGE_CONFIG].relocalize = relocalize;
    g_page_hooks[PAGE_CONFIG].on_distros = populate_distros;
    g_page_hooks[PAGE_CONFIG].on_show = on_show;
    g_page_hooks[PAGE_CONFIG].command = handle_command;
    g_page_hooks[PAGE_CONFIG].notify = handle_notify;

    relocalize();
}
