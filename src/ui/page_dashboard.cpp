// WSL GUI Manager - Dashboard page (Fluent card rows, KPI summary)
// Copyright (c) 2026 Hikaproj - MIT License
#include "app.h"

#include <windowsx.h>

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
    ID_D_NEW = 1015,
    ID_D_KPI_VAL_BASE = 1020,
    ID_D_KPI_LBL_BASE = 1030,
};

const wchar_t* kDistroListClass = L"FluentDistroList";

HWND s_search = nullptr;
HWND s_list = nullptr;
HWND s_summary = nullptr;
HWND s_refresh = nullptr;
HWND s_new = nullptr;
HWND s_shutdown = nullptr;
HWND s_kpi_val[4]{};
HWND s_kpi_lbl[4]{};
std::string s_filter;

const wsl::Distro* find_distro_by_name(const std::string& name)
{
    for (const wsl::Distro& d : g_app.distros) {
        if (d.name == name) return &d;
    }
    return nullptr;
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

void dash_show_more_menu(HWND owner, const std::string& name)
{
    const wsl::Distro* d = find_distro_by_name(name);
    enum { M_RESTART = 1, M_DEFAULT, M_MOVE, M_VERSION, M_CUI, M_DELETE };
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, M_RESTART, widen(trs("dash.action.restart")).c_str());
    UINT def_flags = MF_STRING | ((d && d->is_default) ? MF_GRAYED : 0);
    AppendMenuW(menu, def_flags, M_DEFAULT, widen(trs("dash.action.set_default")).c_str());
    AppendMenuW(menu, MF_STRING, M_MOVE, widen(trs("dash.action.move")).c_str());
    AppendMenuW(menu, MF_STRING, M_VERSION, widen(trs("dash.action.set_version")).c_str());
    AppendMenuW(menu, MF_STRING, M_CUI, widen(trs("dash.action.open_cui")).c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, M_DELETE, widen(trs("dash.action.delete")).c_str());
    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(g_app.hwnd);
    int cmd = static_cast<int>(TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_TOPALIGN, pt.x, pt.y, owner, nullptr));
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
    switch (cmd) {
    case M_RESTART: dash_do_restart(name); break;
    case M_DEFAULT: dash_do_set_default(name); break;
    case M_MOVE: dash_do_move(name); break;
    case M_VERSION: dash_do_set_version(name); break;
    case M_CUI: open_cui_dialog(name); break;
    case M_DELETE: dash_do_delete(name); break;
    default: break;
    }
}

void dash_do_open_cui(const std::string& name)
{
    open_cui_dialog(name);
}

// ---------------------------------------------------------------------------
// Custom distro card list control

struct DistroListData {
    std::vector<wsl::Distro> items;
    int selected = -1;
    int hover_row = -1;
    int hover_btn = -1; // 0 terminal, 1 toggle, 2 folder, 3 more
    int pressed_row = -1;
    int pressed_btn = -1;
    int scroll = 0;
    bool tracking = false;
};

int dash_row_gap()
{
    return fl::scale_px(8);
}

int dash_content_height(const DistroListData* d, int count)
{
    if (count <= 0) return 0;
    int ch = uilayout::distro_card_height(g_app.dpi);
    return count * ch + (count - 1) * dash_row_gap();
}

void dash_hit_test(const DistroListData* d, int W, int x, int y, int* out_row, int* out_btn)
{
    *out_row = -1;
    *out_btn = -1;
    if (!d) return;
    int ch = uilayout::distro_card_height(g_app.dpi);
    int gap = dash_row_gap();
    int card_w = W - fl::scale_px(12);
    for (int i = 0; i < static_cast<int>(d->items.size()); ++i) {
        int ry = -d->scroll + i * (ch + gap);
        if (y < ry || y >= ry + ch) continue;
        if (x < 0 || x >= card_w) return;
        *out_row = i;
        uilayout::Rect card{0, ry, card_w, ch};
        uilayout::DistroActionRects ar = uilayout::distro_action_rects(card, g_app.dpi);
        if (ar.terminal.contains(x, y)) *out_btn = 0;
        else if (ar.toggle.contains(x, y)) *out_btn = 1;
        else if (ar.folder.contains(x, y)) *out_btn = 2;
        else if (ar.more.contains(x, y)) *out_btn = 3;
        return;
    }
}

void dash_activate_button(DistroListData* d, int row, int btn)
{
    if (!d || row < 0 || row >= static_cast<int>(d->items.size())) return;
    std::string name = d->items[static_cast<size_t>(row)].name;
    bool running = d->items[static_cast<size_t>(row)].running;
    switch (btn) {
    case 0: dash_do_open_cui(name); break;
    case 1:
        if (running) dash_do_stop(name);
        else dash_do_start(name);
        break;
    case 2: open_wsl_explorer(name); break;
    case 3: dash_show_more_menu(g_app.hwnd, name); break;
    default: break;
    }
}

void dash_draw_row_button(Gdiplus::Graphics& g, HDC hdc, const uilayout::Rect& r, bool hover, bool primary, fl::Icon icon,
                          const std::wstring& label, bool enabled = true)
{
    const fl::Palette& p = fl::palette();
    float radius = static_cast<float>(fl::scale_px(4));
    Gdiplus::Color fill;
    Gdiplus::Color border;
    Gdiplus::Color fg;
    if (primary && enabled) {
        fill = fl::col(hover ? p.accentHover : p.accent);
        border = fill;
        fg = fl::col(p.accentText);
    } else {
        fill = fl::col(enabled ? (hover ? p.hover : p.surfaceAlt) : p.surface);
        border = fl::col(enabled ? p.borderStrong : p.border);
        fg = fl::col(enabled ? p.text : p.textMuted);
    }
    float fx = static_cast<float>(r.x), fy = static_cast<float>(r.y), fw = static_cast<float>(r.w), fh = static_cast<float>(r.h);
    fl::fill_round(g, fx + 0.5f, fy + 0.5f, fw - 1, fh - 1, radius, fill);
    if (!(primary && enabled)) fl::stroke_round(g, fx + 0.5f, fy + 0.5f, fw - 1, fh - 1, radius, border, 1.0f);
    float isz = static_cast<float>(fl::scale_px(16));
    if (label.empty()) {
        fl::draw_icon(g, icon, fx + (fw - isz) / 2.0f, fy + (fh - isz) / 2.0f, isz, fg, 1.7f);
    } else {
        const fl::FontSet& fs = fl::fonts();
        int tw = fl::text_width(hdc, label, fs.caption);
        float gap = static_cast<float>(fl::scale_px(6));
        float total = isz + gap + static_cast<float>(tw);
        float sx = fx + (fw - total) / 2.0f;
        if (sx < fx + fl::scale_px(4)) sx = fx + fl::scale_px(4);
        fl::draw_icon(g, icon, sx, fy + (fh - isz) / 2.0f, isz, fg, 1.7f);
        Gdiplus::RectF tr(sx + isz + gap, fy, fx + fw - (sx + isz + gap) - fl::scale_px(4), fh);
        fl::text(g, hdc, label, tr, fs.caption, fg, fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
    }
}

void dash_list_paint(HWND hwnd, HDC dc)
{
    DistroListData* d = reinterpret_cast<DistroListData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;
    if (W <= 0 || H <= 0) return;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, W, H);
    HGDIOBJ oldbmp = SelectObject(mem, bmp);
    {
        Gdiplus::Graphics g(mem);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        const fl::Palette& p = fl::palette();
        const fl::FontSet& fs = fl::fonts();
        g.Clear(fl::col(p.window));
        if (!d) {
            // nothing
        } else if (d->items.empty()) {
            float cx = W / 2.0f;
            float cy = static_cast<float>(std::max(H / 2 - fl::scale_px(50), fl::scale_px(20)));
            float isz = static_cast<float>(fl::scale_px(40));
            fl::draw_icon(g, fl::ICON_DASHBOARD, cx - isz / 2, cy, isz, fl::col(p.textMuted), 1.5f);
            Gdiplus::RectF tr(0, cy + isz + fl::scale_px(10), static_cast<float>(W), static_cast<float>(fl::scale_px(48)));
            fl::text(g, mem, widen(trs("dash.empty")), tr, fs.body, fl::col(p.textMuted), fl::TF_CENTER | fl::TF_WRAP);
        } else {
            int ch = uilayout::distro_card_height(g_app.dpi);
            int gap = dash_row_gap();
            int card_w = W - fl::scale_px(12);
            int total_h = dash_content_height(d, static_cast<int>(d->items.size()));
            int max_scroll = total_h > H ? total_h - H : 0;
            if (d->scroll > max_scroll) d->scroll = max_scroll;
            for (int i = 0; i < static_cast<int>(d->items.size()); ++i) {
                int ry = -d->scroll + i * (ch + gap);
                if (ry + ch < 0 || ry > H) continue;
                const wsl::Distro& di = d->items[static_cast<size_t>(i)];
                uilayout::Rect card{0, ry, card_w, ch};
                bool selected = (i == d->selected);
                bool hovered = (i == d->hover_row);
                float fx = static_cast<float>(card.x), fy = static_cast<float>(card.y), fw = static_cast<float>(card.w),
                      fh = static_cast<float>(card.h);
                float radius = static_cast<float>(fl::scale_px(8));
                Gdiplus::Color bg = selected ? fl::col(p.selectedBg) : hovered ? fl::col(p.surfaceAlt) : fl::col(p.surface);
                Gdiplus::Color edge = selected ? fl::col(p.accent) : fl::col(hovered ? p.borderStrong : p.border);
                fl::fill_round(g, fx + 0.5f, fy + 0.5f, fw - 1.0f, fh - 1.0f, radius, bg);
                fl::stroke_round(g, fx + 0.5f, fy + 0.5f, fw - 1.0f, fh - 1.0f, radius, edge, selected ? 1.5f : 1.0f);

                // Status dot
                float dot = static_cast<float>(fl::scale_px(10));
                float dx = fx + static_cast<float>(fl::scale_px(16));
                float dy = fy + static_cast<float>(fl::scale_px(17));
                Gdiplus::SolidBrush dot_brush(fl::col(di.running ? p.success : p.textMuted));
                g.FillEllipse(&dot_brush, dx, dy, dot, dot);

                // Name
                float nx = dx + dot + static_cast<float>(fl::scale_px(12));
                std::wstring name_w = widen(di.name);
                int title_h = fl::scale_px(24);
                int name_w_px = fl::text_width(mem, name_w, fs.title);
                Gdiplus::RectF nr(nx, fy + static_cast<float>(fl::scale_px(8)),
                                  static_cast<float>(name_w_px + fl::scale_px(4)), static_cast<float>(title_h));
                fl::text(g, mem, name_w, nr, fs.title, fl::col(p.text), fl::TF_LEFT | fl::TF_VCENTER);

                // Pills next to the name
                float px = nx + static_cast<float>(name_w_px) + static_cast<float>(fl::scale_px(10));
                float pill_h = static_cast<float>(fl::scale_px(20));
                float pill_y = fy + static_cast<float>(fl::scale_px(10));
                auto draw_pill = [&](const std::wstring& label, COLORREF bg, COLORREF fg) {
                    int tw = fl::text_width(mem, label, fs.caption);
                    float pw = static_cast<float>(tw + fl::scale_px(16));
                    if (px + pw > fx + fw - fl::scale_px(16)) return;
                    fl::fill_round(g, px, pill_y, pw, pill_h, pill_h / 2.0f, fl::col(bg));
                    Gdiplus::RectF pr(px, pill_y, pw, pill_h);
                    fl::text(g, mem, label, pr, fs.caption, fl::col(fg), fl::TF_CENTER | fl::TF_VCENTER);
                    px += pw + static_cast<float>(fl::scale_px(6));
                };
                if (di.is_default) draw_pill(widen(trs("dash.default_badge")), p.pillAccentBg, fl::is_dark() ? p.accent : p.accent);
                if (di.version > 0) {
                    draw_pill(L"WSL " + std::to_wstring(di.version), p.pillNeutralBg, p.pillNeutralText);
                }

                // Sub line: VHDX path and size
                uilayout::DistroActionRects ar = uilayout::distro_action_rects(card, g_app.dpi);
                std::wstring sub;
                if (!di.base_path.empty()) sub += widen(di.base_path);
                if (di.disk_size_bytes > 0) {
                    if (!sub.empty()) sub += L"   ";
                    sub += widen(text::format_bytes(di.disk_size_bytes));
                }
                if (sub.empty()) sub = widen(di.state);
                Gdiplus::RectF sr(nx, fy + static_cast<float>(fl::scale_px(39)),
                                  static_cast<float>(ar.terminal.x - fl::scale_px(14) - static_cast<int>(nx)),
                                  static_cast<float>(fl::scale_px(22)));
                if (sr.Width > 10) {
                    fl::text(g, mem, sub, sr, fs.caption, fl::col(p.textMuted), fl::TF_LEFT | fl::TF_VCENTER | fl::TF_ELLIPSIS);
                }

                // Action buttons
                bool hov_t = hovered && d->hover_btn == 0;
                bool hov_tg = hovered && d->hover_btn == 1;
                bool hov_f = hovered && d->hover_btn == 2;
                bool hov_m = hovered && d->hover_btn == 3;
                dash_draw_row_button(g, mem, ar.terminal, hov_t, false, fl::ICON_TERMINAL, widen(trs("dash.action.terminal")));
                if (di.running) {
                    dash_draw_row_button(g, mem, ar.toggle, hov_tg, false, fl::ICON_STOP, widen(trs("dash.action.stop")));
                } else {
                    dash_draw_row_button(g, mem, ar.toggle, hov_tg, true, fl::ICON_PLAY, widen(trs("dash.action.start")));
                }
                dash_draw_row_button(g, mem, ar.folder, hov_f, false, fl::ICON_FOLDER, widen(trs("dash.action.folder")));
                dash_draw_row_button(g, mem, ar.more, hov_m, false, fl::ICON_MORE, L"");
            }
            if (total_h > H) {
                int track_x = W - fl::scale_px(6);
                int track_w = fl::scale_px(4);
                int track_y = fl::scale_px(4);
                int track_h = H - fl::scale_px(8);
                fl::fill_round(g, static_cast<float>(track_x), static_cast<float>(track_y), static_cast<float>(track_w),
                               static_cast<float>(track_h), static_cast<float>(track_w) / 2.0f, fl::col(p.border, 90));
                int thumb_h = static_cast<int>(static_cast<long long>(track_h) * H / total_h);
                int min_thumb = fl::scale_px(28);
                if (thumb_h < min_thumb) thumb_h = min_thumb;
                if (thumb_h > track_h) thumb_h = track_h;
                int travel = track_h - thumb_h;
                int thumb_y = track_y + (max_scroll > 0 ? static_cast<int>(static_cast<long long>(travel) * d->scroll / max_scroll) : 0);
                fl::fill_round(g, static_cast<float>(track_x), static_cast<float>(thumb_y), static_cast<float>(track_w),
                               static_cast<float>(thumb_h), static_cast<float>(track_w) / 2.0f, fl::col(p.scrollbar));
            }
        }
    }
    BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldbmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

LRESULT CALLBACK distro_list_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    DistroListData* d = reinterpret_cast<DistroListData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_NCCREATE: {
        d = new DistroListData();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_NCDESTROY:
        delete d;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return DefWindowProcW(hwnd, msg, wp, lp);
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        dash_list_paint(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!d) break;
        RECT rc;
        GetClientRect(hwnd, &rc);
        int row = -1, btn = -1;
        dash_hit_test(d, rc.right, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), &row, &btn);
        bool changed = (row != d->hover_row || btn != d->hover_btn);
        d->hover_row = row;
        d->hover_btn = btn;
        if (!d->tracking) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            d->tracking = true;
        }
        if (changed) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (d) {
            d->tracking = false;
            d->hover_row = -1;
            d->hover_btn = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL: {
        if (!d) break;
        RECT rc;
        GetClientRect(hwnd, &rc);
        int total_h = dash_content_height(d, static_cast<int>(d->items.size()));
        int max_scroll = total_h > rc.bottom ? total_h - rc.bottom : 0;
        if (max_scroll <= 0) return 0;
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        d->scroll += delta > 0 ? -fl::scale_px(64) : fl::scale_px(64);
        if (d->scroll < 0) d->scroll = 0;
        if (d->scroll > max_scroll) d->scroll = max_scroll;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (!d) break;
        SetFocus(hwnd);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int row = -1, btn = -1;
        dash_hit_test(d, rc.right, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), &row, &btn);
        d->pressed_row = row;
        d->pressed_btn = btn;
        if (btn < 0 && row >= 0) {
            d->selected = row;
            if (row < static_cast<int>(d->items.size())) {
                wsl::RunOptions r;
                r.distribution = d->items[static_cast<size_t>(row)].name;
                set_preview(wsl::run(r).to_string("wsl.exe"));
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (!d) break;
        RECT rc;
        GetClientRect(hwnd, &rc);
        int row = -1, btn = -1;
        dash_hit_test(d, rc.right, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), &row, &btn);
        if (d->pressed_btn >= 0 && row == d->pressed_row && btn == d->pressed_btn) {
            int act_row = d->pressed_row;
            int act_btn = d->pressed_btn;
            d->pressed_row = -1;
            d->pressed_btn = -1;
            dash_activate_button(d, act_row, act_btn);
        } else {
            d->pressed_row = -1;
            d->pressed_btn = -1;
        }
        return 0;
    }
    case WM_LBUTTONDBLCLK: {
        if (!d) break;
        RECT rc;
        GetClientRect(hwnd, &rc);
        int row = -1, btn = -1;
        dash_hit_test(d, rc.right, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), &row, &btn);
        if (btn < 0 && row >= 0 && row < static_cast<int>(d->items.size())) {
            dash_do_open_cui(d->items[static_cast<size_t>(row)].name);
        }
        return 0;
    }
    case WM_SETCURSOR: {
        if (LOWORD(lp) == HTCLIENT && d) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            RECT rc;
            GetClientRect(hwnd, &rc);
            int row = -1, btn = -1;
            dash_hit_test(d, rc.right, pt.x, pt.y, &row, &btn);
            if (btn >= 0) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void ensure_distro_list_class()
{
    static bool registered = false;
    if (registered) return;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = distro_list_proc;
    wc.hInstance = g_app.inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kDistroListClass;
    RegisterClassExW(&wc);
    registered = true;
}

void dashlist_set(HWND list, const std::vector<wsl::Distro>& items)
{
    if (!list) return;
    DistroListData* d = reinterpret_cast<DistroListData*>(GetWindowLongPtrW(list, GWLP_USERDATA));
    if (!d) return;
    std::string sel_name;
    if (d->selected >= 0 && d->selected < static_cast<int>(d->items.size())) {
        sel_name = d->items[static_cast<size_t>(d->selected)].name;
    }
    d->items = items;
    d->hover_row = -1;
    d->hover_btn = -1;
    d->selected = -1;
    if (!sel_name.empty()) {
        for (size_t i = 0; i < d->items.size(); ++i) {
            if (d->items[i].name == sel_name) {
                d->selected = static_cast<int>(i);
                break;
            }
        }
    }
    d->scroll = 0;
    InvalidateRect(list, nullptr, FALSE);
}

std::string lower_copy(std::string s)
{
    return text::to_lower_ascii(std::move(s));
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

void populate_list()
{
    if (!s_list) return;
    std::string q = lower_copy(text::trim(s_filter));
    std::vector<wsl::Distro> filtered;
    for (const wsl::Distro& d : g_app.distros) {
        if (!q.empty()) {
            std::string state_label = d.running ? trs("dash.state.running") : trs("dash.state.stopped");
            std::string size = d.disk_size_bytes > 0 ? text::format_bytes(d.disk_size_bytes) : std::string("-");
            std::string hay = lower_copy(d.name + " " + d.state + " " + state_label + " " + std::to_string(d.version) + " " +
                                         (d.is_default ? trs("dash.yes") : trs("dash.no")) + " " + d.base_path + " " + size);
            if (hay.find(q) == std::string::npos) continue;
        }
        filtered.push_back(d);
    }
    dashlist_set(s_list, filtered);
    populate_kpis();
    if (g_app.distros.empty()) {
        set_text(s_summary, trs("dash.empty"));
    } else {
        set_text(s_summary, trf("dash.summary", {std::to_string(g_app.distros.size()), std::to_string(
            static_cast<int>(std::count_if(g_app.distros.begin(), g_app.distros.end(), [](const wsl::Distro& d) { return d.running; })))}));
    }
}

void relocalize()
{
    set_text(s_new, trs("dash.new"));
    set_text(s_refresh, trs("btn.refresh"));
    set_text(s_shutdown, trs("dash.action.shutdown_all"));
    const char* kpi_keys[4] = {"dash.kpi.total", "dash.kpi.running", "dash.kpi.stopped", "dash.kpi.default_version"};
    for (int i = 0; i < 4; ++i) set_text(s_kpi_lbl[i], trs(kpi_keys[i]));
    SendMessageW(s_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(widen(trs("dash.search_hint")).c_str()));
    populate_list();
    if (s_list) InvalidateRect(s_list, nullptr, FALSE);
}

void layout(const RECT& area)
{
    HWND host = g_app.hosts[PAGE_DASHBOARD];
    int W = area.right - area.left;
    int x = area.left;
    int y = area.top + fl::scale_px(2);
    int gap = fl::scale_px(12);

    std::vector<uilayout::Rect> kpis = uilayout::kpi_rects(x, y, W, g_app.dpi, gap, fl::scale_px(64));
    for (size_t i = 0; i < kpis.size() && i < 4; ++i) {
        const uilayout::Rect& r = kpis[i];
        fl::host_decor_card(host, r.x, r.y, r.w, r.h);
        MoveWindow(s_kpi_val[i], r.x + fl::scale_px(16), r.y + fl::scale_px(7), r.w - fl::scale_px(32), fl::scale_px(30), TRUE);
        MoveWindow(s_kpi_lbl[i], r.x + fl::scale_px(16), r.y + fl::scale_px(37), r.w - fl::scale_px(32), fl::scale_px(18), TRUE);
    }
    int kpi_bottom = y + uilayout::kpi_total_height(W, g_app.dpi, gap, fl::scale_px(64));
    y = kpi_bottom + fl::scale_px(12);

    int search_w = fl::scale_px(300);
    if (search_w > W - fl::scale_px(120)) search_w = W / 2;
    if (search_w < fl::scale_px(120)) search_w = fl::scale_px(120);
    MoveWindow(s_search, x, y, search_w, fl::scale_px(32), TRUE);
    MoveWindow(s_summary, x + search_w + fl::scale_px(12), y + fl::scale_px(7), W - search_w - fl::scale_px(12),
               fl::scale_px(20), TRUE);
    y += fl::scale_px(32) + fl::scale_px(10);

    int list_h = area.bottom - y - fl::scale_px(2);
    if (list_h < fl::scale_px(140)) list_h = fl::scale_px(140);
    MoveWindow(s_list, x, y, W, list_h, TRUE);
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
    return id >= ID_D_SEARCH && id <= ID_D_KPI_LBL_BASE + 10;
}

} // namespace

void dashboard_create()
{
    HWND parent = g_app.hwnd;
    ensure_distro_list_class();
    s_new = make_header_button(PAGE_DASHBOARD, ID_D_NEW, trs("dash.new"), fl::BtnStyle::Primary);
    if (s_new) fl::set_button_icon(s_new, fl::ICON_PLUS);
    s_refresh = make_header_button(PAGE_DASHBOARD, ID_D_REFRESH, trs("btn.refresh"), fl::BtnStyle::Secondary);
    s_shutdown = make_header_button(PAGE_DASHBOARD, ID_D_SHUTDOWN, trs("dash.action.shutdown_all"), fl::BtnStyle::Secondary);

    for (int i = 0; i < 4; ++i) {
        s_kpi_val[i] = make_heading(parent, ID_D_KPI_VAL_BASE + i, "0");
        s_kpi_lbl[i] = make_caption(parent, ID_D_KPI_LBL_BASE + i, "");
    }
    s_search = make_edit(parent, ID_D_SEARCH);
    s_summary = make_caption(parent, ID_D_SUMMARY, "");
    s_list = CreateWindowExW(0, kDistroListClass, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 10, 10,
                             g_build_parent ? g_build_parent : parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_D_LIST)), g_app.inst, nullptr);
    register_page_control(s_list, PAGE_DASHBOARD);

    g_page_hooks[PAGE_DASHBOARD].layout = layout;
    g_page_hooks[PAGE_DASHBOARD].relocalize = relocalize;
    g_page_hooks[PAGE_DASHBOARD].on_distros = populate_list;
    g_page_hooks[PAGE_DASHBOARD].command = handle_command;

    relocalize();
}
