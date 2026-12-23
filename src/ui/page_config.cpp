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
    int x = area.left;
    int y = area.top;
    int w = area.right - area.left;
    int h = area.bottom - area.top;

    MoveWindow(s_cfg_kind_label, x, y + S(4), S(110), S(20), TRUE);
    MoveWindow(s_kind, x + S(114), y, S(190), S(200), TRUE);
    MoveWindow(s_distro_label, x + S(314), y + S(4), S(120), S(20), TRUE);
    MoveWindow(s_distro, x + S(438), y, S(170), S(200), TRUE);
    MoveWindow(s_load, area.right - S(210), y, S(100), S(24), TRUE);
    MoveWindow(s_save, area.right - S(104), y, S(104), S(24), TRUE);
    y += S(28);
    MoveWindow(s_path_label, x, y, w, S(20), TRUE);
    y += S(22);
    MoveWindow(s_info, x, y, w, S(20), TRUE);
    y += S(22);

    int bottom_part = S(156);
    int list_h = h - (y - area.top) - bottom_part - S(8);
    if (list_h < S(90)) list_h = S(90);
    MoveWindow(s_list, x, y, w, list_h, TRUE);
    y += list_h + S(6);

    MoveWindow(s_value_label, x, y + S(4), S(140), S(20), TRUE);
    MoveWindow(s_value, x + S(144), y, w - S(144) - S(214), S(24), TRUE);
    MoveWindow(s_apply, area.right - S(206), y, S(100), S(24), TRUE);
    MoveWindow(s_reset, area.right - S(100), y, S(100), S(24), TRUE);
    y += S(30);

    MoveWindow(s_raw_label, x, y, S(220), S(18), TRUE);
    y += S(20);
    int raw_h = area.bottom - y - S(22);
    if (raw_h < S(50)) raw_h = S(50);
    MoveWindow(s_raw, x, y, w, raw_h, TRUE);
    MoveWindow(s_hint, x, area.bottom - S(20), w, S(20), TRUE);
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
    s_load = make_button(parent, ID_C_LOAD, "");
    s_save = make_button(parent, ID_C_SAVE, "");
    s_path_label = make_static(parent, ID_C_PATH, "");
    s_info = make_static(parent, ID_C_INFO, "");
    s_list = make_list(parent, ID_C_LIST);
    s_value_label = make_static(parent, ID_C_VALUE_LABEL, "");
    s_value = make_edit(parent, ID_C_VALUE);
    s_apply = make_button(parent, ID_C_APPLY, "");
    s_reset = make_button(parent, ID_C_RESET, "");
    s_raw_label = make_static(parent, ID_C_RAW_LABEL, "");
    s_raw = make_edit(parent, ID_C_RAW, std::string(), true, true, true);
    s_hint = make_static(parent, ID_C_HINT, "");

    g_page_hooks[PAGE_CONFIG].layout = layout;
    g_page_hooks[PAGE_CONFIG].relocalize = relocalize;
    g_page_hooks[PAGE_CONFIG].on_distros = populate_distros;
    g_page_hooks[PAGE_CONFIG].on_show = on_show;
    g_page_hooks[PAGE_CONFIG].command = handle_command;
    g_page_hooks[PAGE_CONFIG].notify = handle_notify;

    relocalize();
}
