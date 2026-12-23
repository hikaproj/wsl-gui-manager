// WSL GUI Manager - Template store page
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

#include <ctime>

namespace {

enum {
    ID_P_SEARCH = 1301,
    ID_P_LIST = 1302,
    ID_P_REFRESH = 1303,
    ID_P_OPEN_FOLDER = 1304,
    ID_P_ADD_COPY = 1305,
    ID_P_ADD_REF = 1306,
    ID_P_USE = 1307,
    ID_P_DELETE = 1308,
    ID_P_SUMMARY = 1309,
    ID_P_HINT = 1310,
};

HWND s_search = nullptr;
HWND s_list = nullptr;
HWND s_refresh = nullptr;
HWND s_open_folder = nullptr;
HWND s_add_copy = nullptr;
HWND s_add_ref = nullptr;
HWND s_use = nullptr;
HWND s_delete = nullptr;
HWND s_summary = nullptr;
HWND s_hint = nullptr;
std::string s_filter;

std::string format_mtime(int64_t epoch)
{
    if (epoch <= 0) return "-";
    std::time_t t = static_cast<std::time_t>(epoch);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tmv);
    return buf;
}

const templates::TemplateInfo* selected_template()
{
    if (!s_list) return nullptr;
    int row = lv_selected(s_list);
    if (row < 0) return nullptr;
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!SendMessageW(s_list, LVM_GETITEMW, 0, reinterpret_cast<LPARAM>(&item))) return nullptr;
    size_t idx = static_cast<size_t>(item.lParam);
    if (idx >= g_app.templatesList.size()) return nullptr;
    return &g_app.templatesList[idx];
}

void update_buttons()
{
    bool has = selected_template() != nullptr;
    enable_ctrl(s_use, has);
    enable_ctrl(s_delete, has);
}

void populate()
{
    if (!s_list) return;
    lv_clear(s_list);
    std::string q = text::to_lower_ascii(text::trim(s_filter));
    int shown = 0;
    for (size_t i = 0; i < g_app.templatesList.size(); ++i) {
        const templates::TemplateInfo& t = g_app.templatesList[i];
        if (!q.empty()) {
            std::string hay = text::to_lower_ascii(t.name + " " + t.kind_name + " " + t.full_path);
            if (hay.find(q) == std::string::npos) continue;
        }
        std::string type = t.kind_name;
        if (t.is_reference) type += " (" + trs("templates.ref_badge") + ")";
        lv_add_row(s_list, {t.name, type, text::format_bytes(t.size_bytes), format_mtime(t.mtime_epoch), t.full_path},
                   static_cast<LPARAM>(i));
        ++shown;
    }
    set_text(s_summary, trf("templates.summary", {std::to_string(g_app.templatesList.size())}));
    update_buttons();
    (void)shown;
}

void relocalize()
{
    set_text(s_refresh, trs("btn.refresh"));
    set_text(s_open_folder, trs("btn.open_folder"));
    set_text(s_add_copy, trs("templates.add_copy"));
    set_text(s_add_ref, trs("templates.add_ref"));
    set_text(s_use, trs("templates.use"));
    set_text(s_delete, trs("btn.delete"));
    set_text(s_hint, trs("templates.hint_use"));
    SendMessageW(s_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("templates.search_hint")).c_str()));
    lv_set_columns(s_list, {
        {trs("dash.col.name"), 250},
        {trs("templates.col.type"), 100},
        {trs("templates.col.size"), 90},
        {trs("templates.col.modified"), 130},
        {trs("templates.col.location"), 340},
    });
    populate();
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_TEMPLATES];
    int x = area.left;
    int y = area.top;
    int W = area.right - area.left;
    int field_h = ui_field_h();
    int btn_h = ui_button_h();
    int cap_h = fl::line_height_kind(fl::FK_CAPTION) + fl::scale_px(2);
    int sw = fl::scale_px(280);
    if (sw > W - fl::scale_px(180)) sw = W / 2;
    if (sw < fl::scale_px(120)) sw = fl::scale_px(120);
    MoveWindow(s_search, x, y, sw, field_h, TRUE);
    int sum_h = cap_h;
    int sum_y = y + (field_h - sum_h) / 2;
    MoveWindow(s_summary, x + sw + fl::scale_px(12), sum_y, W - sw - fl::scale_px(12), sum_h, TRUE);
    y += field_h + fl::scale_px(8);

    std::vector<HWND> btns = {s_add_copy, s_add_ref, s_use, s_delete, s_open_folder, s_refresh};
    y = flow_buttons(g_app.hwnd, btns, x, y, area.right, btn_h, fl::scale_px(8), fl::scale_px(6));
    y += fl::scale_px(8);

    int hint_h = wrap_h_for(s_hint, W);
    int hint_y = area.bottom - hint_h;
    int card_h = hint_y - fl::scale_px(6) - y;
    if (card_h < fl::scale_px(120)) card_h = fl::scale_px(120);
    fl::host_decor_card(host, x, y, W, card_h);
    int lpad = fl::scale_px(10);
    int list_y = y + lpad;
    int list_h = card_h - lpad * 2;
    if (list_h < fl::scale_px(60)) list_h = fl::scale_px(60);
    MoveWindow(s_list, x + lpad, list_y, W - lpad * 2, list_h, TRUE);
    MoveWindow(s_hint, x, hint_y, W, hint_h, TRUE);
}

void use_selected()
{
    const templates::TemplateInfo* t = selected_template();
    if (!t) return;
    templates::TemplateKind kind = templates::detect_kind(t->name);
    if (kind == templates::TemplateKind::Vhdx) {
        transfer_prefill_inplace(templates::suggest_distro_name(t->name), t->full_path);
    } else if (kind == templates::TemplateKind::Wsl) {
        install_prefill_from_file(t->full_path);
    } else {
        transfer_prefill_import(templates::suggest_distro_name(t->name), t->full_path, false);
    }
}

bool handle_command(HWND ctrl, int id, int code)
{
    (void)ctrl;
    if (id == ID_P_SEARCH && code == EN_CHANGE) {
        s_filter = get_text(s_search);
        populate();
        return true;
    }
    if (code != BN_CLICKED) return id >= ID_P_SEARCH && id <= ID_P_HINT;
    switch (id) {
    case ID_P_REFRESH:
        refresh_templates_list();
        return true;
    case ID_P_OPEN_FOLDER:
        templates::ensure_dir(g_app.settings.template_dir);
        open_in_explorer(g_app.settings.template_dir);
        return true;
    case ID_P_ADD_COPY:
    case ID_P_ADD_REF: {
        std::string file;
        if (!open_file_dialog(g_app.hwnd, trs("filter.templates"), trs("templates.add_dialog"), &file)) return true;
        std::string err;
        if (id == ID_P_ADD_COPY) {
            std::string added = templates::add_copy(g_app.settings.template_dir, file, &err);
            if (added.empty()) {
                set_status(trf("status.error_prefix", {trs(("err." + err).c_str())}));
            } else {
                set_status(trf("templates.added", {templates::suggest_distro_name(added)}));
            }
        } else {
            if (!templates::add_reference(g_app.settings.template_dir, file, &err)) {
                set_status(trf("status.error_prefix", {trs(("err." + err).c_str())}));
            } else {
                set_status(trf("templates.added", {templates::suggest_distro_name(file)}));
            }
        }
        refresh_templates_list();
        return true;
    }
    case ID_P_USE:
        use_selected();
        return true;
    case ID_P_DELETE: {
        const templates::TemplateInfo* t = selected_template();
        if (!t) return true;
        std::string name = t->name;
        std::string path = t->full_path;
        bool is_ref = t->is_reference;
        std::string msg = is_ref ? trf("msg.confirm_delete_ref", {name}) : trf("msg.confirm_delete_template", {name});
        if (!g_app.settings.confirm_destructive || confirm_box(g_app.hwnd, msg, trs("dlg.confirm_title"))) {
            std::string err;
            if (!templates::remove(g_app.settings.template_dir, path, &err)) {
                set_status(trf("status.error_prefix", {trs(("err." + err).c_str())}));
            } else {
                set_status(trs("templates.removed"));
            }
            refresh_templates_list();
        }
        return true;
    }
    default:
        break;
    }
    return id >= ID_P_SEARCH && id <= ID_P_HINT;
}

bool handle_notify(NMHDR* hdr, LRESULT* result)
{
    if (!hdr || hdr->idFrom != ID_P_LIST) return false;
    if (hdr->code == LVN_ITEMCHANGED) {
        update_buttons();
        return true;
    }
    if (hdr->code == NM_DBLCLK) {
        use_selected();
        if (result) *result = 0;
        return true;
    }
    return false;
}

} // namespace

void templates_create()
{
    HWND parent = g_app.hwnd;
    s_search = make_edit(parent, ID_P_SEARCH);
    s_summary = make_caption(parent, ID_P_SUMMARY, "");
    s_refresh = make_button_style(parent, ID_P_REFRESH, "", fl::BtnStyle::Secondary);
    s_add_copy = make_button_style(parent, ID_P_ADD_COPY, "", fl::BtnStyle::Primary);
    s_add_ref = make_button_style(parent, ID_P_ADD_REF, "", fl::BtnStyle::Secondary);
    s_use = make_button_style(parent, ID_P_USE, "", fl::BtnStyle::Secondary);
    s_delete = make_button_style(parent, ID_P_DELETE, "", fl::BtnStyle::Secondary);
    s_open_folder = make_button_style(parent, ID_P_OPEN_FOLDER, "", fl::BtnStyle::Secondary);
    s_hint = make_caption(parent, ID_P_HINT, "");
    s_list = make_list(parent, ID_P_LIST);

    g_page_hooks[PAGE_TEMPLATES].layout = layout;
    g_page_hooks[PAGE_TEMPLATES].relocalize = relocalize;
    g_page_hooks[PAGE_TEMPLATES].on_templates = populate;
    g_page_hooks[PAGE_TEMPLATES].on_show = refresh_templates_list;
    g_page_hooks[PAGE_TEMPLATES].command = handle_command;
    g_page_hooks[PAGE_TEMPLATES].notify = handle_notify;

    relocalize();
}
