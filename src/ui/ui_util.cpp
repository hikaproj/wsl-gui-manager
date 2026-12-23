// WSL GUI Manager - Win32 UI utility helpers
// Copyright (c) 2026 Hikaproj - MIT License
#include "ui_util.h"
#include "app.h"

#include <shlobj.h>
#include <commdlg.h>

int g_building_page = -1;
HWND g_build_parent = nullptr;

static HWND factory_parent(HWND given)
{
    return g_build_parent ? g_build_parent : given;
}

static LRESULT CALLBACK edit_subclass_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR)
{
    switch (msg) {
    case WM_NCPAINT: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        HDC dc = GetWindowDC(h);
        if (dc) {
            RECT rc;
            GetWindowRect(h, &rc);
            OffsetRect(&rc, -rc.left, -rc.top);
            const fl::Palette& p = fl::palette();
            COLORREF c = (GetFocus() == h) ? p.accent : p.borderStrong;
            HBRUSH br = CreateSolidBrush(c);
            RECT top{0, 0, rc.right, 1};
            RECT bottom{0, rc.bottom - 1, rc.right, rc.bottom};
            RECT left{0, 0, 1, rc.bottom};
            RECT right{rc.right - 1, 0, rc.right, rc.bottom};
            FillRect(dc, &top, br);
            FillRect(dc, &bottom, br);
            FillRect(dc, &left, br);
            FillRect(dc, &right, br);
            DeleteObject(br);
            ReleaseDC(h, dc);
        }
        return r;
    }
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        DefSubclassProc(h, msg, wp, lp);
        RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
        return 0;
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, edit_subclass_proc, 1);
        break;
    default:
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

std::wstring widen(const std::string& s)
{
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], n);
    return out;
}

std::string narrow(const std::wstring& w)
{
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return std::string();
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &out[0], n, nullptr, nullptr);
    return out;
}

std::wstring get_window_text_w(HWND h)
{
    if (!h) return std::wstring();
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return std::wstring();
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    int got = GetWindowTextW(h, &buf[0], len + 1);
    buf.resize(static_cast<size_t>(got > 0 ? got : 0));
    return buf;
}

std::string get_text(HWND h)
{
    return narrow(get_window_text_w(h));
}

void set_text(HWND h, const std::string& utf8)
{
    if (h) SetWindowTextW(h, widen(utf8).c_str());
}

void set_text_w(HWND h, const std::wstring& text)
{
    if (h) SetWindowTextW(h, text.c_str());
}

int S(int px)
{
    return MulDiv(px, g_app.dpi, 96);
}

static HWND register_created(HWND h)
{
    if (g_building_page >= 0 && h) {
        register_page_control(h, g_building_page);
    }
    return h;
}

static void apply_factory_font(HWND h, int kind)
{
    if (!h) return;
    fl::set_font_kind(h, kind);
}

HWND make_static(HWND parent, int id, const std::string& text, bool bold)
{
    HWND h = CreateWindowExW(0, L"STATIC", widen(text).c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    apply_factory_font(h, bold ? fl::FK_BODY_BOLD : fl::FK_BODY);
    return register_created(h);
}

HWND make_section(HWND parent, int id, const std::string& text)
{
    HWND h = CreateWindowExW(0, L"STATIC", widen(text).c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    apply_factory_font(h, fl::FK_SECTION);
    return register_created(h);
}

HWND make_caption(HWND parent, int id, const std::string& text)
{
    HWND h = CreateWindowExW(0, L"STATIC", widen(text).c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    fl::set_font_kind(h, fl::FK_CAPTION);
    fl::set_muted(h, true);
    return register_created(h);
}

HWND make_heading(HWND parent, int id, const std::string& text)
{
    HWND h = CreateWindowExW(0, L"STATIC", widen(text).c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    apply_factory_font(h, fl::FK_HEADING);
    return register_created(h);
}

HWND make_button_style(HWND parent, int id, const std::string& text, fl::BtnStyle style)
{
    HWND h = CreateWindowExW(0, fl::kButtonClass, widen(text).c_str(),
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    if (h) {
        fl::set_font_kind(h, fl::FK_BODY);
        fl::set_button_style(h, style);
    }
    return register_created(h);
}

HWND make_button(HWND parent, int id, const std::string& text, int style)
{
    (void)style;
    return make_button_style(parent, id, text, fl::BtnStyle::Secondary);
}

HWND make_check(HWND parent, int id, const std::string& text)
{
    HWND h = CreateWindowExW(0, fl::kToggleClass, widen(text).c_str(),
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_MULTILINE,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    if (h) fl::set_font_kind(h, fl::FK_BODY);
    return register_created(h);
}

HWND make_edit(HWND parent, int id, const std::string& text, bool multiline, bool readonly, bool mono)
{
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER;
    if (multiline) {
        style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER;
    }
    if (readonly) {
        style |= ES_READONLY;
    }
    HWND h = CreateWindowExW(0, L"EDIT", widen(text).c_str(), style, 0, 0, 10, 10, factory_parent(parent),
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_app.inst, nullptr);
    if (h) {
        if (mono) SetPropW(h, L"wslgm_mono", reinterpret_cast<HANDLE>(1));
        fl::set_font_kind(h, mono ? fl::FK_MONO : fl::FK_BODY);
        if (!multiline) {
            SendMessageW(h, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(S(7), S(7)));
        } else {
            SendMessageW(h, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(S(8), S(8)));
        }
        SetWindowSubclass(h, edit_subclass_proc, 1, 0);
    }
    return register_created(h);
}

HWND make_combo(HWND parent, int id, bool editable)
{
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST;
    if (editable) {
        style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL;
    }
    HWND h = CreateWindowExW(0, L"COMBOBOX", L"", style, 0, 0, 10, 200, factory_parent(parent),
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_app.inst, nullptr);
    if (h) fl::set_font_kind(h, fl::FK_BODY);
    return register_created(h);
}

HWND make_list(HWND parent, int id)
{
    HWND h = CreateWindowExW(0, WC_LISTVIEWW, L"",
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL,
                             0, 0, 10, 10, factory_parent(parent), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             g_app.inst, nullptr);
    if (h) {
        ListView_SetExtendedListViewStyle(h, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
        fl::set_font_kind(h, fl::FK_BODY);
    }
    return register_created(h);
}

void lv_set_columns(HWND lv, const std::vector<std::pair<std::string, int>>& cols)
{
    if (!lv) return;
    ListView_DeleteAllItems(lv);
    while (ListView_DeleteColumn(lv, 0)) {
    }
    HDC dc = GetDC(lv);
    HFONT f = fl::fonts().body;
    for (size_t i = 0; i < cols.size(); ++i) {
        std::wstring title = widen(cols[i].first);
        int need = fl::text_width(dc, title, f) + S(28);
        int w = S(cols[i].second);
        if (w < need) w = need;
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.cx = w;
        col.pszText = &title[0];
        col.iSubItem = static_cast<int>(i);
        SendMessageW(lv, LVM_INSERTCOLUMNW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&col));
    }
    if (dc) ReleaseDC(lv, dc);
}

void lv_clear(HWND lv)
{
    if (lv) ListView_DeleteAllItems(lv);
}

int lv_add_row(HWND lv, const std::vector<std::string>& cols, LPARAM data)
{
    if (!lv || cols.empty()) return -1;
    std::wstring first = widen(cols[0]);
    LVITEMW item{};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = ListView_GetItemCount(lv);
    item.iSubItem = 0;
    item.pszText = &first[0];
    item.lParam = data;
    int idx = static_cast<int>(SendMessageW(lv, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&item)));
    for (size_t c = 1; c < cols.size(); ++c) {
        std::wstring text = widen(cols[c]);
        LVITEMW sub{};
        sub.iSubItem = static_cast<int>(c);
        sub.pszText = &text[0];
        SendMessageW(lv, LVM_SETITEMTEXTW, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&sub));
    }
    return idx;
}

int lv_selected(HWND lv)
{
    if (!lv) return -1;
    return ListView_GetNextItem(lv, -1, LVNI_SELECTED);
}

void lv_ensure_visible(HWND lv, int index)
{
    if (lv && index >= 0) ListView_EnsureVisible(lv, index, FALSE);
}

void lv_set_columns_widths(HWND lv, const std::vector<int>& widths)
{
    if (!lv) return;
    for (size_t i = 0; i < widths.size(); ++i) {
        ListView_SetColumnWidth(lv, static_cast<int>(i), S(widths[i]));
    }
}

void combo_reset(HWND combo)
{
    if (combo) SendMessageW(combo, CB_RESETCONTENT, 0, 0);
}

void combo_add(HWND combo, const std::string& utf8)
{
    if (combo) SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(utf8).c_str()));
}

void combo_set(HWND combo, const std::string& utf8)
{
    if (!combo) return;
    int idx = static_cast<int>(SendMessageW(combo, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                                             reinterpret_cast<LPARAM>(widen(utf8).c_str())));
    if (idx == CB_ERR) {
        combo_add(combo, utf8);
        idx = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0)) - 1;
    }
    SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(idx), 0);
}

int combo_selected(HWND combo)
{
    if (!combo) return -1;
    LRESULT r = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    return r == CB_ERR ? -1 : static_cast<int>(r);
}

void combo_set_index(HWND combo, int idx)
{
    if (combo && idx >= 0) SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(idx), 0);
}

std::string combo_text(HWND combo)
{
    if (!combo) return std::string();
    int len = GetWindowTextLengthW(combo);
    if (len <= 0) {
        int idx = combo_selected(combo);
        if (idx < 0) return std::string();
        len = static_cast<int>(SendMessageW(combo, CB_GETLBTEXTLEN, static_cast<WPARAM>(idx), 0));
        if (len <= 0) return std::string();
        std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
        SendMessageW(combo, CB_GETLBTEXT, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&buf[0]));
        return narrow(buf.c_str());
    }
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(combo, &buf[0], len + 1);
    return narrow(buf.c_str());
}

static std::wstring build_filter_w(const std::string& utf8_pairs)
{
    std::wstring wf = widen(utf8_pairs);
    for (wchar_t& c : wf) {
        if (c == L'|') c = L'\0';
    }
    wf.push_back(L'\0');
    wf.push_back(L'\0');
    return wf;
}

bool open_file_dialog(HWND owner, const std::string& filter_pairs, const std::string& title, std::string* out_path,
                      const std::string& initial_dir)
{
    if (!out_path) return false;
    std::wstring filter = build_filter_w(filter_pairs);
    std::wstring buf(32768, L'\0');
    if (!initial_dir.empty()) {
        std::wstring init = widen(initial_dir);
        wcsncpy(&buf[0], init.c_str(), buf.size() - 1);
    }
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = &buf[0];
    ofn.nMaxFile = static_cast<DWORD>(buf.size());
    std::wstring title_w = widen(title);
    ofn.lpstrTitle = title_w.empty() ? nullptr : title_w.c_str();
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetOpenFileNameW(&ofn)) return false;
    *out_path = narrow(buf.c_str());
    return true;
}

bool save_file_dialog(HWND owner, const std::string& filter_pairs, const std::string& title, const std::string& default_name,
                      const std::string& default_ext, std::string* out_path)
{
    if (!out_path) return false;
    std::wstring filter = build_filter_w(filter_pairs);
    std::wstring buf(32768, L'\0');
    if (!default_name.empty()) {
        std::wstring dn = widen(default_name);
        wcsncpy(&buf[0], dn.c_str(), buf.size() - 1);
    }
    std::wstring defext = widen(default_ext);
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = &buf[0];
    ofn.nMaxFile = static_cast<DWORD>(buf.size());
    std::wstring title_w = widen(title);
    ofn.lpstrTitle = title_w.empty() ? nullptr : title_w.c_str();
    ofn.lpstrDefExt = default_ext.empty() ? nullptr : defext.c_str();
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetSaveFileNameW(&ofn)) return false;
    *out_path = narrow(buf.c_str());
    return true;
}

bool browse_folder(HWND owner, const std::string& title, std::string* out_path)
{
    if (!out_path) return false;
    std::wstring title_w = widen(title);
    BROWSEINFOW bi{};
    bi.hwndOwner = owner;
    bi.lpszTitle = title_w.c_str();
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_USENEWUI;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return false;
    wchar_t path[MAX_PATH] = {0};
    bool ok = SHGetPathFromIDListW(pidl, path) != FALSE;
    CoTaskMemFree(pidl);
    if (!ok) return false;
    *out_path = narrow(path);
    return true;
}

void set_clipboard_text(const std::string& utf8)
{
    if (!OpenClipboard(g_app.hwnd)) return;
    EmptyClipboard();
    std::wstring wtext = widen(utf8);
    size_t bytes = (wtext.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem) {
        void* p = GlobalLock(mem);
        if (p) {
            memcpy(p, wtext.c_str(), bytes);
            GlobalUnlock(mem);
            SetClipboardData(CF_UNICODETEXT, mem);
        } else {
            GlobalFree(mem);
        }
    }
    CloseClipboard();
}

void open_in_explorer(const std::string& path)
{
    ShellExecuteW(nullptr, L"open", widen(path).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void open_wsl_explorer(const std::string& distro)
{
    std::wstring arg = L"\"\\\\wsl.localhost\\" + widen(distro) + L"\"";
    HINSTANCE r = ShellExecuteW(nullptr, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) {
        std::wstring arg2 = L"\"\\\\wsl$\\" + widen(distro) + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", arg2.c_str(), nullptr, SW_SHOWNORMAL);
    }
}

void msg_info(HWND parent, const std::string& text, const std::string& title)
{
    MessageBoxW(parent, widen(text).c_str(), widen(title).c_str(), MB_OK | MB_ICONINFORMATION);
}

void msg_error(HWND parent, const std::string& text, const std::string& title)
{
    MessageBoxW(parent, widen(text).c_str(), widen(title).c_str(), MB_OK | MB_ICONERROR);
}

bool confirm_box(HWND parent, const std::string& text, const std::string& title)
{
    return MessageBoxW(parent, widen(text).c_str(), widen(title).c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES;
}

int measure_text_width(HWND hwnd, const std::string& utf8, HFONT font)
{
    std::wstring wtext = widen(utf8);
    HDC dc = GetDC(hwnd);
    if (!dc) return S(80);
    HGDIOBJ old = font ? SelectObject(dc, font) : nullptr;
    SIZE sz{};
    GetTextExtentPoint32W(dc, wtext.c_str(), static_cast<int>(wtext.size()), &sz);
    if (old) SelectObject(dc, old);
    ReleaseDC(hwnd, dc);
    return sz.cx;
}

// ---------------------------------------------------------------------------
// Font-metric helpers

int line_h_for(HWND ctrl)
{
    HFONT f = nullptr;
    if (ctrl) {
        f = reinterpret_cast<HFONT>(SendMessageW(ctrl, WM_GETFONT, 0, 0));
        if (!f) f = fl::font_for_kind(fl::get_font_kind(ctrl));
    }
    if (!f) f = fl::fonts().body;
    return fl::line_height(f);
}

int text_w_for(HWND ctrl, const std::string& utf8)
{
    if (!ctrl) return 0;
    HDC dc = GetDC(ctrl);
    if (!dc) return 0;
    HFONT f = reinterpret_cast<HFONT>(SendMessageW(ctrl, WM_GETFONT, 0, 0));
    if (!f) f = fl::fonts().body;
    int w = fl::text_width(dc, widen(utf8), f);
    ReleaseDC(ctrl, dc);
    return w;
}

int ui_body_line_h() { return fl::line_height_kind(fl::FK_BODY); }
int ui_caption_line_h() { return fl::line_height_kind(fl::FK_CAPTION); }
int ui_section_line_h() { return fl::line_height_kind(fl::FK_SECTION); }
int ui_heading_line_h() { return fl::line_height_kind(fl::FK_HEADING); }

int ui_button_h()
{
    int h = ui_body_line_h() + S(12);
    int min_h = S(30);
    return h > min_h ? h : min_h;
}

int ui_field_h()
{
    int h = ui_body_line_h() + S(10);
    int min_h = S(26);
    return h > min_h ? h : min_h;
}

int wrap_h_for(HWND ctrl, int width)
{
    if (!ctrl || width <= 0) return 0;
    HFONT f = reinterpret_cast<HFONT>(SendMessageW(ctrl, WM_GETFONT, 0, 0));
    if (!f) f = fl::fonts().body;
    std::wstring text = get_window_text_w(ctrl);
    int h = fl::wrapped_text_height(text, width, f);
    int lh = fl::line_height(f);
    if (h < lh) h = lh;
    return h + S(2);
}

int checkbox_h(HWND chk, int width)
{
    if (!chk) return ui_button_h();
    int glyph = S(24);
    int text_w = width - glyph;
    if (text_w < S(40)) text_w = S(40);
    int h = wrap_h_for(chk, text_w) + S(4);
    int min_h = line_h_for(chk) + S(8);
    if (h < min_h) h = min_h;
    return h;
}

int button_w_fit(HWND btn, int min_w)
{
    int w = 0;
    if (btn) {
        std::wstring label = get_window_text_w(btn);
        HDC dc = GetDC(btn);
        if (dc) {
            HFONT f = reinterpret_cast<HFONT>(SendMessageW(btn, WM_GETFONT, 0, 0));
            if (!f) f = fl::fonts().body;
            w = fl::text_width(dc, label, f);
            ReleaseDC(btn, dc);
        }
    }
    w += S(28);
    if (w < min_w) w = min_w;
    if (w < S(64)) w = S(64);
    return w;
}

int max_label_width(const std::vector<HWND>& labels, int min_w)
{
    int w = min_w;
    for (HWND lbl : labels) {
        if (!lbl) continue;
        std::wstring text = get_window_text_w(lbl);
        HDC dc = GetDC(lbl);
        if (!dc) continue;
        HFONT f = reinterpret_cast<HFONT>(SendMessageW(lbl, WM_GETFONT, 0, 0));
        if (!f) f = fl::fonts().body;
        int tw = fl::text_width(dc, text, f);
        ReleaseDC(lbl, dc);
        if (tw > w) w = tw;
    }
    return w;
}

void move_label(HWND lbl, int x, int row_y, int row_h, int w)
{
    if (!lbl) return;
    int lh = line_h_for(lbl) + S(2);
    int y = row_y + (row_h - lh) / 2;
    if (y < row_y) y = row_y;
    MoveWindow(lbl, x, y, w, lh, TRUE);
}

int flow_buttons(HWND parent, const std::vector<HWND>& buttons, int x, int y, int max_x, int row_h, int gap_x, int gap_y)
{
    int cx = x;
    int cy = y;
    bool any_in_row = false;
    for (HWND b : buttons) {
        if (!b) continue;
        int bw = button_w_fit(b, S(80));
        if (any_in_row && cx + bw > max_x) {
            cx = x;
            cy += row_h + gap_y;
            any_in_row = false;
        }
        MoveWindow(b, cx, cy, bw, row_h, TRUE);
        cx += bw + gap_x;
        any_in_row = true;
    }
    return cy + row_h;
}

// ---------------------------------------------------------------------------
// Modal input prompt (Fluent styled)
namespace {

struct PromptState {
    std::string label;
    std::string value;
    bool accepted = false;
    bool done = false;
    HWND edit = nullptr;
    HWND ok = nullptr;
    HWND cancel = nullptr;
    HWND label_w = nullptr;
};

LRESULT CALLBACK prompt_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    PromptState* st = reinterpret_cast<PromptState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        st = reinterpret_cast<PromptState*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        fl::apply_window_chrome(hwnd);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int pad = S(18);
        int bh = ui_button_h();
        int fh = ui_field_h();
        int label_h = fl::wrapped_text_height(widen(st->label), rc.right - pad * 2, fl::fonts().body) + S(2);
        if (label_h < fl::line_height_kind(fl::FK_BODY) + S(2)) label_h = fl::line_height_kind(fl::FK_BODY) + S(2);
        st->label_w = CreateWindowExW(0, L"STATIC", widen(st->label).c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                      pad, pad, rc.right - pad * 2, label_h, hwnd, nullptr, g_app.inst, nullptr);
        fl::set_font_kind(st->label_w, fl::FK_BODY);
        int edit_y = pad + label_h + S(8);
        st->edit = CreateWindowExW(0, L"EDIT", widen(st->value).c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER,
                                   pad, edit_y, rc.right - pad * 2, fh, hwnd,
                                   reinterpret_cast<HMENU>(101), g_app.inst, nullptr);
        fl::set_font_kind(st->edit, fl::FK_BODY);
        SendMessageW(st->edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(S(8), S(8)));
        SetWindowSubclass(st->edit, edit_subclass_proc, 1, 0);
        std::string ok_text = i18n::tr(g_app.lang, "btn.ok");
        std::string cancel_text = i18n::tr(g_app.lang, "btn.cancel");
        int bw_ok = S(88), bw_cancel = S(88);
        {
            HDC dc = GetDC(hwnd);
            if (dc) {
                int tw1 = fl::text_width(dc, widen(ok_text), fl::fonts().body) + S(32);
                int tw2 = fl::text_width(dc, widen(cancel_text), fl::fonts().body) + S(32);
                if (tw1 > bw_ok) bw_ok = tw1;
                if (tw2 > bw_cancel) bw_cancel = tw2;
                ReleaseDC(hwnd, dc);
            }
        }
        int by = rc.bottom - pad - bh;
        st->ok = CreateWindowExW(0, fl::kButtonClass, widen(ok_text).c_str(),
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                 rc.right - pad - bw_ok - bw_cancel - S(8), by, bw_ok, bh, hwnd,
                                 reinterpret_cast<HMENU>(IDOK), g_app.inst, nullptr);
        st->cancel = CreateWindowExW(0, fl::kButtonClass, widen(cancel_text).c_str(),
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     rc.right - pad - bw_cancel, by, bw_cancel, bh, hwnd,
                                     reinterpret_cast<HMENU>(IDCANCEL), g_app.inst, nullptr);
        fl::set_font_kind(st->ok, fl::FK_BODY);
        fl::set_font_kind(st->cancel, fl::FK_BODY);
        if (st->ok) fl::set_button_style(st->ok, fl::BtnStyle::Primary);
        SetFocus(st->edit);
        SendMessageW(st->edit, EM_SETSEL, 0, -1);
        return 0;
    }
    case WM_NCDESTROY:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        break;
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wp), &rc, fl::window_brush());
        return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        return reinterpret_cast<LRESULT>(fl::ctl_color(reinterpret_cast<HDC>(wp), reinterpret_cast<HWND>(lp), msg));
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == IDOK && st) {
            wchar_t buf[4096] = {0};
            GetWindowTextW(st->edit, buf, 4095);
            st->value = narrow(buf);
            st->accepted = true;
            st->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        if (id == IDCANCEL && st) {
            st->accepted = false;
            st->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && st) {
            st->accepted = false;
            st->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        if (wp == VK_RETURN && st) {
            wchar_t buf[4096] = {0};
            GetWindowTextW(st->edit, buf, 4095);
            st->value = narrow(buf);
            st->accepted = true;
            st->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        if (st) {
            st->accepted = false;
            st->done = true;
        }
        DestroyWindow(hwnd);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

bool prompt_input(HWND parent, const std::string& title, const std::string& label, std::string* value)
{
    if (!value) return false;
    static bool registered = false;
    const wchar_t* cls = L"WSLGuiPromptWindow";
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = prompt_proc;
        wc.hInstance = g_app.inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        wc.lpszClassName = cls;
        RegisterClassExW(&wc);
        registered = true;
    }
    PromptState st;
    st.label = label;
    st.value = *value;
    int wpx = S(460);
    int pad = S(18);
    int label_h = fl::wrapped_text_height(widen(label), wpx - pad * 2, fl::fonts().body) + S(2);
    int min_label_h = fl::line_height_kind(fl::FK_BODY) + S(2);
    if (label_h < min_label_h) label_h = min_label_h;
    int client_h = pad + label_h + S(8) + ui_field_h() + S(14) + ui_button_h() + pad;
    RECT adj{0, 0, wpx, client_h};
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRectEx(&adj, style, FALSE, WS_EX_DLGMODALFRAME);
    int hpx = adj.bottom - adj.top;
    wpx = adj.right - adj.left;
    RECT prc{};
    if (parent) GetWindowRect(parent, &prc);
    int x = parent ? prc.left + ((prc.right - prc.left) - wpx) / 2 : CW_USEDEFAULT;
    int y = parent ? prc.top + ((prc.bottom - prc.top) - hpx) / 2 : CW_USEDEFAULT;
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, cls, widen(title).c_str(),
                                WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, wpx, hpx, parent, nullptr, g_app.inst, &st);
    if (!hwnd) return false;
    if (parent) EnableWindow(parent, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    MSG msg{};
    while (IsWindow(hwnd) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && (msg.wParam == VK_RETURN || msg.wParam == VK_ESCAPE)) {
            SendMessageW(hwnd, WM_COMMAND, msg.wParam == VK_RETURN ? IDOK : IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (parent) {
        EnableWindow(parent, TRUE);
        SetForegroundWindow(parent);
    }
    if (st.accepted) {
        *value = st.value;
        return true;
    }
    return false;
}
