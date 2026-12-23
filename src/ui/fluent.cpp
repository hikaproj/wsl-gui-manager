// WSL GUI Manager - Native Windows control toolkit implementation
// Copyright (c) 2026 Hikaproj - MIT License
//
// The UI deliberately uses Windows standard controls (WC_BUTTONW push buttons
// and BS_AUTOCHECKBOX check boxes, EDIT, COMBOBOX, LISTVIEW with the Explorer
// theme) and plain GDI drawing on opaque, FillRect-initialised surfaces.
// No GDI+ custom control paint and no transparent/alpha overlays remain, so
// controls can never show an unpainted black bitmap.
#include "fluent.h"
#include "ui_util.h"

#include <windowsx.h>
#include <uxtheme.h>

#include <cmath>
#include <cstring>
#include <cwchar>

namespace fl {

namespace {

bool g_inited = false;

wsltheme::Mode g_mode = wsltheme::Mode::System;
bool g_sys_dark = false;
bool g_dark = false;
Palette g_pal;
Palette g_pal_light;
Palette g_pal_dark;
FontSet g_fonts;
int g_dpi = 96;
HBRUSH g_br_window = nullptr;
HBRUSH g_br_surface = nullptr;
HBRUSH g_br_input = nullptr;
HBRUSH g_br_log = nullptr;
HBRUSH g_br_sidebar = nullptr;

// Dwmapi dynamic entry points
typedef HRESULT(WINAPI* PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
typedef HRESULT(WINAPI* PFN_DwmGetColorizationColor)(DWORD*, BOOL*);
HMODULE g_dwm = nullptr;
PFN_DwmSetWindowAttribute p_DwmSetWindowAttribute = nullptr;
PFN_DwmGetColorizationColor p_DwmGetColorizationColor = nullptr;

// Uxtheme dynamic ordinals (dark mode support on Win10 1809+ / Win11)
typedef void(WINAPI* PFN_SetPreferredAppMode)(int);
typedef BOOL(WINAPI* PFN_AllowDarkModeForWindow)(HWND, BOOL);
typedef void(WINAPI* PFN_FlushMenuThemes)(void);
HMODULE g_ux = nullptr;
PFN_SetPreferredAppMode p_SetPreferredAppMode = nullptr;
PFN_AllowDarkModeForWindow p_AllowDarkModeForWindow = nullptr;
PFN_FlushMenuThemes p_FlushMenuThemes = nullptr;

constexpr const wchar_t* kPropFontKind = L"fl_font_kind";
constexpr const wchar_t* kPropMuted = L"fl_muted";
constexpr const wchar_t* kPropLog = L"fl_log";
constexpr const wchar_t* kPropBtnStyle = L"fl_btn_style";

struct EnumFaceCtx {
    bool found = false;
};

int CALLBACK enum_face_proc(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM lp)
{
    EnumFaceCtx* ctx = reinterpret_cast<EnumFaceCtx*>(lp);
    if (ctx) ctx->found = true;
    return 0;
}

bool face_exists(const wchar_t* name)
{
    EnumFaceCtx ctx{false};
    HDC dc = GetDC(nullptr);
    if (!dc) return false;
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, name, LF_FACESIZE - 1);
    EnumFontFamiliesExW(dc, &lf, enum_face_proc, reinterpret_cast<LPARAM>(&ctx), 0);
    ReleaseDC(nullptr, dc);
    return ctx.found;
}

const wchar_t* pick_face(const std::vector<const wchar_t*>& candidates)
{
    for (const wchar_t* c : candidates) {
        if (face_exists(c)) return c;
    }
    return L"Segoe UI";
}

const wchar_t* pick_ui_face()
{
    LANGID lang = GetUserDefaultUILanguage();
    unsigned primary = lang & 0x3FF;
    std::vector<const wchar_t*> list;
    if (primary == 0x11) { // Japanese
        list = {L"Yu Gothic UI", L"Meiryo UI", L"Segoe UI"};
    } else if (primary == 0x04) { // Chinese
        list = {L"Microsoft YaHei UI", L"Segoe UI"};
    } else if (primary == 0x12) { // Korean
        list = {L"Malgun Gothic", L"Segoe UI"};
    } else {
        list = {L"Segoe UI"};
    }
    return pick_face(list);
}

const wchar_t* pick_mono_face()
{
    return pick_face({L"Cascadia Mono", L"Cascadia Code", L"Consolas", L"Courier New"});
}

void destroy_fonts()
{
    HFONT* all[] = {&g_fonts.body, &g_fonts.bodyBold, &g_fonts.caption, &g_fonts.section, &g_fonts.heading,
                    &g_fonts.title, &g_fonts.mono, &g_fonts.monoSmall};
    for (HFONT* f : all) {
        if (*f) {
            DeleteObject(*f);
            *f = nullptr;
        }
    }
}

void rebuild_brushes()
{
    HBRUSH* all[] = {&g_br_window, &g_br_surface, &g_br_input, &g_br_log, &g_br_sidebar};
    for (HBRUSH* b : all) {
        if (*b) {
            DeleteObject(*b);
            *b = nullptr;
        }
    }
    const Palette& p = g_pal;
    g_br_window = CreateSolidBrush(p.window);
    g_br_surface = CreateSolidBrush(p.surface);
    g_br_input = CreateSolidBrush(p.inputBg);
    g_br_log = CreateSolidBrush(p.logBg);
    g_br_sidebar = CreateSolidBrush(p.sidebar);
}

COLORREF default_accent(bool dark)
{
    return dark ? RGB(76, 194, 255) : RGB(0, 103, 192);
}

void build_palettes()
{
    const bool first = g_pal_light.window == 0;
    if (first) {
        Palette& l = g_pal_light;
        l.window = RGB(243, 243, 243);
        l.sidebar = RGB(235, 235, 235);
        l.sidebarBorder = RGB(224, 224, 224);
        l.surface = RGB(255, 255, 255);
        l.surfaceAlt = RGB(249, 249, 249);
        l.border = RGB(222, 222, 222);
        l.borderStrong = RGB(196, 196, 196);
        l.text = RGB(26, 26, 26);
        l.textSecondary = RGB(82, 82, 82);
        l.textMuted = RGB(112, 112, 112);
        l.accentText = RGB(255, 255, 255);
        l.hover = RGB(240, 240, 240);
        l.pressed = RGB(228, 228, 228);
        l.danger = RGB(196, 43, 28);
        l.dangerHover = RGB(168, 34, 22);
        l.dangerText = RGB(255, 255, 255);
        l.success = RGB(15, 123, 15);
        l.warning = RGB(157, 93, 0);
        l.inputBg = RGB(255, 255, 255);
        l.logBg = RGB(248, 248, 248);
        l.scrollbar = RGB(196, 196, 196);
        l.scrollbarHover = RGB(138, 138, 138);
        l.pillNeutralBg = RGB(240, 240, 240);
        l.pillNeutralText = RGB(68, 68, 68);
        l.pillSuccessBg = RGB(230, 244, 230);
        l.pillSuccessText = RGB(15, 91, 15);
        l.pillDangerBg = RGB(253, 231, 233);
        l.pillDangerText = RGB(168, 0, 26);
        l.divider = RGB(236, 236, 236);

        Palette& d = g_pal_dark;
        d.window = RGB(32, 32, 32);
        d.sidebar = RGB(38, 38, 38);
        d.sidebarBorder = RGB(52, 52, 52);
        d.surface = RGB(43, 43, 43);
        d.surfaceAlt = RGB(50, 50, 50);
        d.border = RGB(60, 60, 60);
        d.borderStrong = RGB(86, 86, 86);
        d.text = RGB(255, 255, 255);
        d.textSecondary = RGB(208, 208, 208);
        d.textMuted = RGB(155, 155, 155);
        d.accentText = RGB(0, 0, 0);
        d.hover = RGB(56, 56, 56);
        d.pressed = RGB(46, 46, 46);
        d.danger = RGB(196, 43, 28);
        d.dangerHover = RGB(214, 61, 46);
        d.dangerText = RGB(255, 255, 255);
        d.success = RGB(108, 203, 95);
        d.warning = RGB(252, 225, 0);
        d.inputBg = RGB(31, 31, 31);
        d.logBg = RGB(27, 27, 27);
        d.scrollbar = RGB(90, 90, 90);
        d.scrollbarHover = RGB(140, 140, 140);
        d.pillNeutralBg = RGB(58, 58, 58);
        d.pillNeutralText = RGB(224, 224, 224);
        d.pillSuccessBg = RGB(30, 58, 30);
        d.pillSuccessText = RGB(156, 224, 154);
        d.pillDangerBg = RGB(74, 32, 32);
        d.pillDangerText = RGB(255, 180, 180);
        d.divider = RGB(53, 53, 53);
    }

    // Accent color: system accent (DwmGetColorizationColor), falling back to Fluent blue.
    COLORREF sys_accent = 0;
    bool have_accent = false;
    if (p_DwmGetColorizationColor) {
        DWORD color = 0;
        BOOL opaque = FALSE;
        if (SUCCEEDED(p_DwmGetColorizationColor(&color, &opaque))) {
            int r = static_cast<int>((color >> 16) & 0xFF);
            int g = static_cast<int>((color >> 8) & 0xFF);
            int b = static_cast<int>(color & 0xFF);
            int lum = (r * 299 + g * 587 + b * 114) / 1000;
            if (lum > 24 && lum < 232) {
                sys_accent = RGB(r, g, b);
                have_accent = true;
            }
        }
    }

    // Light palette accent
    g_pal_light.accent = have_accent ? sys_accent : default_accent(false);
    {
        int r = GetRValue(g_pal_light.accent), g = GetGValue(g_pal_light.accent), b = GetBValue(g_pal_light.accent);
        g_pal_light.accentHover = RGB(r + (255 - r) * 12 / 100, g + (255 - g) * 12 / 100, b + (255 - b) * 12 / 100);
        g_pal_light.accentPressed = RGB(r * 86 / 100, g * 86 / 100, b * 86 / 100);
        int lum = (r * 299 + g * 587 + b * 114) / 1000;
        g_pal_light.accentText = lum > 160 ? RGB(0, 0, 0) : RGB(255, 255, 255);
        g_pal_light.accentSoft = blend(g_pal_light.accent, g_pal_light.surface, 13);
        g_pal_light.selectedBg = g_pal_light.accentSoft;
        g_pal_light.pillAccentBg = g_pal_light.accentSoft;
    }
    // Dark palette accent
    g_pal_dark.accent = have_accent ? sys_accent : default_accent(true);
    if (have_accent) {
        int r = GetRValue(g_pal_dark.accent), g = GetGValue(g_pal_dark.accent), b = GetBValue(g_pal_dark.accent);
        int lum0 = (r * 299 + g * 587 + b * 114) / 1000;
        if (lum0 < 110) {
            // Lift dark system accents so they stay legible on the dark surface.
            int add = 110 - lum0;
            r = r + add > 255 ? 255 : r + add;
            g = g + add > 255 ? 255 : g + add;
            b = b + add > 255 ? 255 : b + add;
            g_pal_dark.accent = RGB(r, g, b);
        }
    }
    {
        int r = GetRValue(g_pal_dark.accent), g = GetGValue(g_pal_dark.accent), b = GetBValue(g_pal_dark.accent);
        g_pal_dark.accentHover = RGB(r + (255 - r) * 14 / 100, g + (255 - g) * 14 / 100, b + (255 - b) * 14 / 100);
        g_pal_dark.accentPressed = RGB(r * 84 / 100, g * 84 / 100, b * 84 / 100);
        int lum = (r * 299 + g * 587 + b * 114) / 1000;
        g_pal_dark.accentText = lum > 150 ? RGB(0, 0, 0) : RGB(255, 255, 255);
        g_pal_dark.accentSoft = blend(g_pal_dark.accent, g_pal_dark.surface, 18);
        g_pal_dark.selectedBg = g_pal_dark.accentSoft;
        g_pal_dark.pillAccentBg = g_pal_dark.accentSoft;
    }
}

void update_palette()
{
    g_pal = g_dark ? g_pal_dark : g_pal_light;
    rebuild_brushes();
}

void load_dynamic_libs()
{
    if (!g_dwm) g_dwm = LoadLibraryW(L"dwmapi.dll");
    if (g_dwm) {
        if (!p_DwmSetWindowAttribute)
            p_DwmSetWindowAttribute = reinterpret_cast<PFN_DwmSetWindowAttribute>(GetProcAddress(g_dwm, "DwmSetWindowAttribute"));
        if (!p_DwmGetColorizationColor)
            p_DwmGetColorizationColor = reinterpret_cast<PFN_DwmGetColorizationColor>(GetProcAddress(g_dwm, "DwmGetColorizationColor"));
    }
    if (!g_ux) {
        g_ux = LoadLibraryW(L"uxtheme.dll");
        if (g_ux) {
            p_SetPreferredAppMode = reinterpret_cast<PFN_SetPreferredAppMode>(GetProcAddress(g_ux, MAKEINTRESOURCEA(135)));
            p_AllowDarkModeForWindow = reinterpret_cast<PFN_AllowDarkModeForWindow>(GetProcAddress(g_ux, MAKEINTRESOURCEA(133)));
            p_FlushMenuThemes = reinterpret_cast<PFN_FlushMenuThemes>(GetProcAddress(g_ux, MAKEINTRESOURCEA(136)));
        }
    }
}

void apply_app_mode()
{
    if (!p_SetPreferredAppMode) return;
    int pref = 1; // AllowDark: let Windows choose for system mode
    if (g_mode == wsltheme::Mode::Dark) pref = 2;       // ForceDark
    else if (g_mode == wsltheme::Mode::Light) pref = 3; // ForceLight
    p_SetPreferredAppMode(pref);
    if (p_FlushMenuThemes) p_FlushMenuThemes();
}

bool is_checkbox_button(HWND hwnd)
{
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE) & BS_TYPEMASK;
    return style == BS_CHECKBOX || style == BS_AUTOCHECKBOX || style == BS_3STATE || style == BS_AUTO3STATE ||
           style == BS_RADIOBUTTON || style == BS_AUTORADIOBUTTON;
}

void maybe_apply_dark_to_window(HWND hwnd)
{
    if (!hwnd) return;
    if (p_AllowDarkModeForWindow) p_AllowDarkModeForWindow(hwnd, g_dark ? TRUE : FALSE);
    wchar_t cls[64] = {0};
    GetClassNameW(hwnd, cls, 63);
    if (wcscmp(cls, L"Edit") == 0 || wcscmp(cls, L"ComboBox") == 0 || wcscmp(cls, L"ComboBoxEx32") == 0) {
        if (g_dark) SetWindowTheme(hwnd, L"DarkMode_CFD", nullptr);
        else SetWindowTheme(hwnd, nullptr, nullptr);
    } else if (wcscmp(cls, WC_LISTVIEWW) == 0) {
        SetWindowTheme(hwnd, g_dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        ListView_SetBkColor(hwnd, g_pal.surface);
        ListView_SetTextBkColor(hwnd, g_pal.surface);
        ListView_SetTextColor(hwnd, g_pal.text);
        HWND hdr = ListView_GetHeader(hwnd);
        if (hdr) {
            if (g_dark) {
                SetWindowTheme(hdr, L"DarkMode_ItemsView", nullptr);
                if (p_AllowDarkModeForWindow) p_AllowDarkModeForWindow(hdr, TRUE);
            } else {
                SetWindowTheme(hdr, L"Explorer", nullptr);
            }
        }
        InvalidateRect(hwnd, nullptr, TRUE);
    } else if (wcscmp(cls, L"Button") == 0) {
        if (g_dark) {
            SetWindowTheme(hwnd, L"DarkMode_Explorer", nullptr);
        } else if (is_checkbox_button(hwnd)) {
            SetWindowTheme(hwnd, nullptr, nullptr);
        } else {
            SetWindowTheme(hwnd, L"Explorer", nullptr);
        }
        InvalidateRect(hwnd, nullptr, TRUE);
    } else if (wcscmp(cls, L"ScrollBar") == 0) {
        SetWindowTheme(hwnd, g_dark ? L"DarkMode_Explorer" : nullptr, nullptr);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

// ---------------------------------------------------------------------------
// Scrollable page host

struct DecorItem {
    RECT rc{};
};

struct HostData {
    std::vector<DecorItem> decor;
    int scroll_y = 0;
    int content_h = 0;
    bool dragging = false;
    int drag_offset = 0;
};

struct ScrollMetrics {
    bool visible = false;
    int track_x = 0, track_y = 0, track_w = 0, track_h = 0;
    int thumb_y = 0, thumb_h = 0;
};

ScrollMetrics scroll_metrics(HWND host, const HostData* d)
{
    ScrollMetrics m;
    RECT rc;
    GetClientRect(host, &rc);
    int H = rc.bottom - rc.top;
    if (!d || H <= 0 || d->content_h <= H) return m;
    int sx = scale_px(6);
    m.visible = true;
    m.track_w = scale_px(4);
    m.track_x = rc.right - sx - m.track_w;
    m.track_y = scale_px(4);
    m.track_h = H - scale_px(8);
    if (m.track_h < 1) m.track_h = 1;
    int max_scroll = d->content_h - H;
    m.thumb_h = static_cast<int>(static_cast<long long>(m.track_h) * H / d->content_h);
    int min_thumb = scale_px(28);
    if (m.thumb_h < min_thumb) m.thumb_h = min_thumb;
    if (m.thumb_h > m.track_h) m.thumb_h = m.track_h;
    int travel = m.track_h - m.thumb_h;
    int pos = max_scroll > 0 ? static_cast<int>(static_cast<long long>(travel) * d->scroll_y / max_scroll) : 0;
    if (pos < 0) pos = 0;
    if (pos > travel) pos = travel;
    m.thumb_y = m.track_y + pos;
    return m;
}

void host_paint(HWND hwnd, HDC dc)
{
    HostData* d = reinterpret_cast<HostData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right - rc.left;
    int H = rc.bottom - rc.top;
    if (W <= 0 || H <= 0) return;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, W, H);
    HGDIOBJ oldbmp = SelectObject(mem, bmp);
    {
        const Palette& p = palette();
        RECT full{0, 0, W, H};
        // Always initialise the offscreen bitmap before drawing anything.
        FillRect(mem, &full, g_br_window);
        if (d) {
            for (const DecorItem& it : d->decor) {
                int cw = it.rc.right - it.rc.left;
                int ch = it.rc.bottom - it.rc.top;
                if (cw <= 1 || ch <= 1) continue;
                gdi_fill(mem, it.rc, p.surface);
                gdi_frame(mem, it.rc, p.border, 1);
            }
            ScrollMetrics m = scroll_metrics(hwnd, d);
            if (m.visible) {
                RECT track{m.track_x, m.track_y, m.track_x + m.track_w, m.track_y + m.track_h};
                gdi_fill(mem, track, blend(p.window, p.border, 70));
                RECT thumb{m.track_x, m.thumb_y, m.track_x + m.track_w, m.thumb_y + m.thumb_h};
                gdi_fill(mem, thumb, p.scrollbar);
            }
        }
    }
    BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldbmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

LRESULT CALLBACK host_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    HostData* d = reinterpret_cast<HostData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_NCCREATE: {
        d = new HostData();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_NCDESTROY:
        delete d;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return DefWindowProcW(hwnd, msg, wp, lp);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        host_paint(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        host_scroll_by(hwnd, delta > 0 ? -scale_px(72) : scale_px(72));
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (!d) break;
        ScrollMetrics m = scroll_metrics(hwnd, d);
        if (!m.visible) break;
        POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        RECT thumb{m.track_x - scale_px(4), m.thumb_y, m.track_x + m.track_w + scale_px(4), m.thumb_y + m.thumb_h};
        if (PtInRect(&thumb, pt)) {
            d->dragging = true;
            d->drag_offset = pt.y - m.thumb_y;
            SetCapture(hwnd);
        } else {
            RECT track{m.track_x - scale_px(6), m.track_y, m.track_x + m.track_w + scale_px(6), m.track_y + m.track_h};
            if (PtInRect(&track, pt)) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                int page = static_cast<int>(static_cast<float>(rc.bottom) * 0.85f);
                host_scroll_by(hwnd, pt.y < m.thumb_y ? -page : page);
            }
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (d && d->dragging) {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int H = rc.bottom - rc.top;
            if (H > 0) {
                int max_scroll = d->content_h - H;
                if (max_scroll < 0) max_scroll = 0;
                ScrollMetrics m = scroll_metrics(hwnd, d);
                int travel = m.track_h - m.thumb_h;
                if (travel > 0) {
                    int y = GET_Y_LPARAM(lp) - d->drag_offset;
                    int rel = y - m.track_y;
                    if (rel < 0) rel = 0;
                    if (rel > travel) rel = travel;
                    host_set_scroll_y(hwnd, static_cast<int>(static_cast<long long>(max_scroll) * rel / travel));
                }
            }
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (d && d->dragging) {
            d->dragging = false;
            if (GetCapture() == hwnd) ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (d) d->dragging = false;
        return 0;
    case WM_SETCURSOR: {
        if (LOWORD(lp) == HTCLIENT && d) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            ScrollMetrics m = scroll_metrics(hwnd, d);
            if (m.visible) {
                RECT hit{m.track_x - scale_px(5), m.track_y, m.track_x + m.track_w + scale_px(5), m.track_y + m.track_h};
                if (PtInRect(&hit, pt)) {
                    SetCursor(LoadCursorW(nullptr, IDC_HAND));
                    return TRUE;
                }
            }
        }
        break;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR:
        return reinterpret_cast<LRESULT>(ctl_color(reinterpret_cast<HDC>(wp), reinterpret_cast<HWND>(lp), msg));
    case WM_COMMAND:
        if (GetParent(hwnd)) {
            SendMessageW(GetParent(hwnd), msg, wp, lp);
            return 0;
        }
        break;
    case WM_NOTIFY:
        if (GetParent(hwnd)) {
            return SendMessageW(GetParent(hwnd), msg, wp, lp);
        }
        break;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Background lookup for static labels and check boxes

HBRUSH control_background(HWND ctrl, COLORREF* out_bg)
{
    const Palette& p = g_pal;
    COLORREF bg = p.window;
    HBRUSH br = g_br_window;
    HWND parent = ctrl ? GetParent(ctrl) : nullptr;
    if (parent) {
        wchar_t pcls[32] = {0};
        GetClassNameW(parent, pcls, 31);
        if (wcscmp(pcls, kHostClass) == 0) {
            HostData* hd = reinterpret_cast<HostData*>(GetWindowLongPtrW(parent, GWLP_USERDATA));
            RECT r;
            GetWindowRect(ctrl, &r);
            POINT pt{(r.left + r.right) / 2, (r.top + r.bottom) / 2};
            ScreenToClient(parent, &pt);
            if (hd) {
                for (const DecorItem& it : hd->decor) {
                    if (pt.x >= it.rc.left && pt.x < it.rc.right && pt.y >= it.rc.top && pt.y < it.rc.bottom) {
                        bg = p.surface;
                        br = g_br_surface;
                        break;
                    }
                }
            }
        }
    }
    if (out_bg) *out_bg = bg;
    return br;
}

} // namespace

// ---------------------------------------------------------------------------
// Public functions

int scale_px(int px)
{
    return (px * g_dpi + 48) / 96;
}

COLORREF blend(COLORREF a, COLORREF b, int b_percent)
{
    if (b_percent < 0) b_percent = 0;
    if (b_percent > 100) b_percent = 100;
    int ar = GetRValue(a), ag = GetGValue(a), ab = GetBValue(a);
    int br = GetRValue(b), bg = GetGValue(b), bb = GetBValue(b);
    int r = (ar * (100 - b_percent) + br * b_percent) / 100;
    int g = (ag * (100 - b_percent) + bg * b_percent) / 100;
    int bl = (ab * (100 - b_percent) + bb * b_percent) / 100;
    return RGB(r, g, bl);
}

void gdi_fill(HDC dc, const RECT& rc, COLORREF color)
{
    if (!dc) return;
    HBRUSH br = CreateSolidBrush(color);
    FillRect(dc, &rc, br);
    DeleteObject(br);
}

void gdi_frame(HDC dc, const RECT& rc, COLORREF color, int width)
{
    if (!dc || width <= 0) return;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;
    if (width > w / 2) width = w / 2;
    if (width > h / 2) width = h / 2;
    if (width <= 0) {
        gdi_fill(dc, rc, color);
        return;
    }
    RECT top{rc.left, rc.top, rc.right, rc.top + width};
    RECT bottom{rc.left, rc.bottom - width, rc.right, rc.bottom};
    RECT left{rc.left, rc.top, rc.left + width, rc.bottom};
    RECT right{rc.right - width, rc.top, rc.right, rc.bottom};
    gdi_fill(dc, top, color);
    gdi_fill(dc, bottom, color);
    gdi_fill(dc, left, color);
    gdi_fill(dc, right, color);
}

void gdi_round_fill(HDC dc, const RECT& rc, int radius, COLORREF fill, COLORREF border, int border_width)
{
    if (!dc) return;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;
    if (radius < 0) radius = 0;
    if (radius > (w < h ? w : h) / 2) radius = (w < h ? w : h) / 2;
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = (border_width > 0) ? CreatePen(PS_SOLID, border_width, border) : CreatePen(PS_NULL, 0, border);
    HGDIOBJ ob = SelectObject(dc, br);
    HGDIOBJ op = SelectObject(dc, pen);
    int d = radius * 2;
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, d, d);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(br);
    DeleteObject(pen);
}

void gdi_draw_text(HDC dc, const std::wstring& s, const RECT& rc, HFONT font, COLORREF color, UINT flags)
{
    if (!dc || !font || s.empty()) return;
    HGDIOBJ oldf = SelectObject(dc, font);
    int oldmode = SetBkMode(dc, TRANSPARENT);
    COLORREF oldcolor = SetTextColor(dc, color);
    RECT r = rc;
    DrawTextW(dc, s.c_str(), static_cast<int>(s.size()), &r, flags | DT_NOPREFIX);
    SetTextColor(dc, oldcolor);
    SetBkMode(dc, oldmode);
    SelectObject(dc, oldf);
}

int text_width(HDC hdc, const std::wstring& s, HFONT font)
{
    if (!hdc || s.empty() || !font) return 0;
    HGDIOBJ old = SelectObject(hdc, font);
    SIZE sz{};
    GetTextExtentPoint32W(hdc, s.c_str(), static_cast<int>(s.size()), &sz);
    if (old) SelectObject(hdc, old);
    return sz.cx;
}

int text_height(HDC hdc, HFONT font)
{
    if (!hdc || !font) return 0;
    HGDIOBJ old = SelectObject(hdc, font);
    TEXTMETRICW tm{};
    GetTextMetricsW(hdc, &tm);
    if (old) SelectObject(hdc, old);
    return tm.tmHeight + tm.tmExternalLeading;
}

int line_height(HFONT font)
{
    if (!font) return 0;
    HDC dc = GetDC(nullptr);
    if (!dc) return 0;
    int h = text_height(dc, font);
    ReleaseDC(nullptr, dc);
    return h;
}

int line_height_kind(int kind)
{
    return line_height(font_for_kind(kind));
}

int wrapped_text_height(const std::wstring& s, int width, HFONT font)
{
    if (s.empty() || width <= 0 || !font) return line_height(font);
    HDC dc = GetDC(nullptr);
    if (!dc) return line_height(font);
    HGDIOBJ old = SelectObject(dc, font);
    RECT r{0, 0, width, 0};
    DrawTextW(dc, s.c_str(), static_cast<int>(s.size()), &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(nullptr, dc);
    int h = r.bottom - r.top;
    int lh = line_height(font);
    return h > lh ? h : lh;
}

// ---------------------------------------------------------------------------
// Theme & fonts

bool system_dark()
{
    return g_sys_dark;
}

bool is_dark()
{
    return g_dark;
}

const Palette& palette()
{
    return g_pal;
}

void refresh_system_state()
{
    DWORD light = 1;
    DWORD size = sizeof(light);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size) == ERROR_SUCCESS) {
        g_sys_dark = (light == 0);
    } else {
        g_sys_dark = false;
    }
    g_dark = wsltheme::resolve_dark(g_mode, g_sys_dark);
    build_palettes();
    update_palette();
}

void set_theme_mode(wsltheme::Mode mode)
{
    g_mode = mode;
    g_dark = wsltheme::resolve_dark(g_mode, g_sys_dark);
    build_palettes();
    update_palette();
    apply_app_mode();
}

wsltheme::Mode theme_mode()
{
    return g_mode;
}

void rebuild_fonts(int dpi)
{
    if (dpi <= 0) dpi = 96;
    g_dpi = dpi;
    destroy_fonts();

    // Start from the Windows system message font so standard controls and
    // labels share the native Windows 10/11 typeface and metrics.
    LOGFONTW base{};
    bool got = false;
    NONCLIENTMETRICSW ncm{};
    ncm.cbSize = sizeof(ncm);
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0) && ncm.lfMessageFont.lfFaceName[0]) {
        base = ncm.lfMessageFont;
        got = true;
    }
    int sys_dpi = 96;
    HDC sdc = GetDC(nullptr);
    if (sdc) {
        int d = GetDeviceCaps(sdc, LOGPIXELSY);
        if (d > 0) sys_dpi = d;
        ReleaseDC(nullptr, sdc);
    }
    if (!got) {
        base = LOGFONTW{};
        lstrcpynW(base.lfFaceName, pick_ui_face(), LF_FACESIZE);
        base.lfHeight = -MulDiv(9, sys_dpi, 72);
        base.lfWeight = FW_NORMAL;
    }
    base.lfQuality = CLEARTYPE_QUALITY;
    base.lfOutPrecision = OUT_DEFAULT_PRECIS;
    base.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    if (base.lfHeight == 0) base.lfHeight = -12;

    auto make_font = [&](int percent, int weight, const wchar_t* face_override) -> HFONT {
        LOGFONTW lf = base;
        int h = MulDiv(base.lfHeight, g_dpi, sys_dpi);
        if (percent != 100) h = MulDiv(h, percent, 100);
        if (h == 0) h = -MulDiv(10, g_dpi, 96);
        lf.lfHeight = h;
        lf.lfWeight = weight;
        if (face_override) lstrcpynW(lf.lfFaceName, face_override, LF_FACESIZE);
        return CreateFontIndirectW(&lf);
    };

    int base_weight = base.lfWeight > 0 ? base.lfWeight : FW_NORMAL;
    const wchar_t* mono = pick_mono_face();
    g_fonts.body = make_font(100, base_weight, nullptr);
    g_fonts.bodyBold = make_font(100, FW_SEMIBOLD, nullptr);
    g_fonts.caption = make_font(92, FW_NORMAL, nullptr);
    g_fonts.title = make_font(120, FW_SEMIBOLD, nullptr);
    g_fonts.section = make_font(140, FW_SEMIBOLD, nullptr);
    g_fonts.heading = make_font(195, FW_SEMIBOLD, nullptr);
    g_fonts.mono = make_font(100, FW_NORMAL, mono);
    g_fonts.monoSmall = make_font(92, FW_NORMAL, mono);
}

const FontSet& fonts()
{
    return g_fonts;
}

HFONT font_for_kind(int kind)
{
    switch (kind) {
    case FK_BODY_BOLD: return g_fonts.bodyBold;
    case FK_CAPTION: return g_fonts.caption;
    case FK_SECTION: return g_fonts.section;
    case FK_HEADING: return g_fonts.heading;
    case FK_MONO: return g_fonts.mono;
    case FK_MONO_SMALL: return g_fonts.monoSmall;
    case FK_TITLE: return g_fonts.title;
    case FK_BODY:
    default: return g_fonts.body;
    }
}

void set_font_kind(HWND ctrl, int kind)
{
    if (!ctrl) return;
    SetPropW(ctrl, kPropFontKind, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(kind + 1)));
    apply_font_to_control(ctrl);
}

int get_font_kind(HWND ctrl)
{
    if (!ctrl) return FK_BODY;
    HANDLE h = GetPropW(ctrl, kPropFontKind);
    if (!h) return FK_BODY;
    int v = static_cast<int>(reinterpret_cast<INT_PTR>(h)) - 1;
    if (v < FK_BODY || v > FK_MONO_SMALL) return FK_BODY;
    return v;
}

void set_muted(HWND ctrl, bool muted)
{
    if (!ctrl) return;
    if (muted) SetPropW(ctrl, kPropMuted, reinterpret_cast<HANDLE>(1));
    else RemovePropW(ctrl, kPropMuted);
    InvalidateRect(ctrl, nullptr, TRUE);
}

bool is_muted(HWND ctrl)
{
    return ctrl && GetPropW(ctrl, kPropMuted) != nullptr;
}

void apply_font_to_control(HWND ctrl)
{
    if (!ctrl) return;
    HFONT f = font_for_kind(get_font_kind(ctrl));
    if (GetPropW(ctrl, L"wslgm_mono")) f = g_fonts.mono;
    if (f) SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(f), TRUE);
}

void apply_control_theme(HWND ctrl)
{
    if (!ctrl) return;
    maybe_apply_dark_to_window(ctrl);
    apply_font_to_control(ctrl);
}

void apply_theme_recursive(HWND root)
{
    if (!root) return;
    maybe_apply_dark_to_window(root);
    EnumChildWindows(root, [](HWND child, LPARAM) -> BOOL {
        apply_control_theme(child);
        return TRUE;
    }, 0);
}

void apply_window_chrome(HWND hwnd)
{
    if (!hwnd) return;
    if (p_DwmSetWindowAttribute) {
        BOOL dark = g_dark ? TRUE : FALSE;
        HRESULT hr = p_DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)); // DWMWA_USE_IMMERSIVE_DARK_MODE
        if (FAILED(hr)) {
            p_DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark)); // pre-20H1 builds
        }
        int corner = 2; // DWMWCP_ROUND (Windows 11)
        p_DwmSetWindowAttribute(hwnd, 33, &corner, sizeof(corner));
        // Mica is intentionally not requested: opaque standard controls do not
        // blend with a backdrop, so the window keeps a clean flat background.
    }
    if (p_AllowDarkModeForWindow) p_AllowDarkModeForWindow(hwnd, g_dark ? TRUE : FALSE);
}

HBRUSH ctl_color(HDC hdc, HWND ctrl, UINT msg)
{
    const Palette& p = g_pal;
    switch (msg) {
    case WM_CTLCOLORSTATIC: {
        wchar_t cls[32] = {0};
        if (ctrl) GetClassNameW(ctrl, cls, 31);
        if (ctrl && (lstrcmpiW(cls, L"Edit") == 0 || lstrcmpiW(cls, L"ComboBox") == 0)) {
            // Read-only edit controls and the static portion of combo boxes arrive here.
            bool is_log = GetPropW(ctrl, kPropLog) != nullptr;
            COLORREF bg = is_log ? p.logBg : p.inputBg;
            SetBkColor(hdc, bg);
            SetTextColor(hdc, is_log ? p.textSecondary : p.text);
            return is_log ? g_br_log : g_br_input;
        }
        // Static labels and check boxes paint their own solid background matching
        // the surface they sit on.
        COLORREF bg = p.window;
        HBRUSH br = control_background(ctrl, &bg);
        SetBkColor(hdc, bg);
        SetBkMode(hdc, OPAQUE);
        SetTextColor(hdc, is_muted(ctrl) ? p.textMuted : p.text);
        return br;
    }
    case WM_CTLCOLOREDIT: {
        bool is_log = ctrl && GetPropW(ctrl, kPropLog) != nullptr;
        COLORREF bg = is_log ? p.logBg : p.inputBg;
        SetBkColor(hdc, bg);
        SetTextColor(hdc, is_log ? p.textSecondary : p.text);
        return is_log ? g_br_log : g_br_input;
    }
    case WM_CTLCOLORLISTBOX:
        SetBkColor(hdc, p.inputBg);
        SetTextColor(hdc, p.text);
        return g_br_input;
    case WM_CTLCOLORBTN: {
        // Themed push buttons ignore this brush; check boxes use it for the
        // text background, so match the card surface like static labels.
        COLORREF bg = p.window;
        HBRUSH br = control_background(ctrl, &bg);
        SetBkColor(hdc, bg);
        SetBkMode(hdc, OPAQUE);
        SetTextColor(hdc, p.text);
        return br;
    }
    case WM_CTLCOLORDLG:
        SetBkColor(hdc, p.window);
        return g_br_window;
    case WM_CTLCOLORSCROLLBAR:
        return g_br_window;
    default:
        break;
    }
    return g_br_window;
}

HBRUSH window_brush()
{
    return g_br_window;
}

void init(HINSTANCE inst)
{
    if (g_inited) return;
    load_dynamic_libs();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = 0;
    wc.lpfnWndProc = host_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kHostClass;
    wc.hbrBackground = nullptr;
    RegisterClassExW(&wc);

    build_palettes();
    update_palette();
    apply_app_mode();
    g_inited = true;
}

void shutdown()
{
    if (!g_inited) return;
    destroy_fonts();
    HBRUSH* all[] = {&g_br_window, &g_br_surface, &g_br_input, &g_br_log, &g_br_sidebar};
    for (HBRUSH* b : all) {
        if (*b) {
            DeleteObject(*b);
            *b = nullptr;
        }
    }
    g_inited = false;
}

// ---------------------------------------------------------------------------
// Standard control helpers

void set_button_style(HWND btn, BtnStyle style)
{
    if (!btn) return;
    SetPropW(btn, kPropBtnStyle, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(style) + 1));
    LONG_PTR st = GetWindowLongPtrW(btn, GWL_STYLE);
    st &= ~static_cast<LONG_PTR>(BS_TYPEMASK);
    st |= (style == BtnStyle::Primary) ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON;
    SetWindowLongPtrW(btn, GWL_STYLE, st);
    if (is_dark()) SetWindowTheme(btn, L"DarkMode_Explorer", nullptr);
    else SetWindowTheme(btn, L"Explorer", nullptr);
    InvalidateRect(btn, nullptr, TRUE);
}

void set_button_icon(HWND btn, Icon icon)
{
    // Standard buttons are text-only; the icon is remembered for compatibility.
    if (btn) SetPropW(btn, L"fl_btn_icon", reinterpret_cast<HANDLE>(static_cast<INT_PTR>(icon)));
}

void toggle_set(HWND toggle, bool checked)
{
    if (toggle) SendMessageW(toggle, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
}

bool toggle_get(HWND toggle)
{
    return toggle && SendMessageW(toggle, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

// ---------------------------------------------------------------------------
// Host helpers

void host_decor_reset(HWND host)
{
    HostData* d = host ? reinterpret_cast<HostData*>(GetWindowLongPtrW(host, GWLP_USERDATA)) : nullptr;
    if (d) d->decor.clear();
}

void host_clear_decor(HWND host)
{
    host_decor_reset(host);
}

void host_decor_card(HWND host, int x, int y, int w, int h)
{
    HostData* d = host ? reinterpret_cast<HostData*>(GetWindowLongPtrW(host, GWLP_USERDATA)) : nullptr;
    if (!d) return;
    DecorItem it;
    it.rc = {x, y, x + w, y + h};
    d->decor.push_back(it);
}

void host_decor_card_accent(HWND host, int x, int y, int w, int h)
{
    host_decor_card(host, x, y, w, h);
}

void host_decor_round(HWND host, int x, int y, int w, int h)
{
    host_decor_card(host, x, y, w, h);
}

void host_scroll_by(HWND host, int delta)
{
    host_set_scroll_y(host, host_scroll_y(host) + delta);
}

int host_scroll_y(HWND host)
{
    HostData* d = host ? reinterpret_cast<HostData*>(GetWindowLongPtrW(host, GWLP_USERDATA)) : nullptr;
    return d ? d->scroll_y : 0;
}

void host_set_scroll_y(HWND host, int y)
{
    HostData* d = host ? reinterpret_cast<HostData*>(GetWindowLongPtrW(host, GWLP_USERDATA)) : nullptr;
    if (!d) return;
    RECT rc;
    GetClientRect(host, &rc);
    int H = rc.bottom - rc.top;
    int max_scroll = d->content_h > H ? d->content_h - H : 0;
    if (y < 0) y = 0;
    if (y > max_scroll) y = max_scroll;
    if (y == d->scroll_y) return;
    d->scroll_y = y;
    InvalidateRect(host, nullptr, FALSE);
    HWND parent = GetParent(host);
    if (parent) {
        SendMessageW(parent, WM_APP + 120, 0, reinterpret_cast<LPARAM>(host));
    }
}

int host_content_height(HWND host)
{
    HostData* d = host ? reinterpret_cast<HostData*>(GetWindowLongPtrW(host, GWLP_USERDATA)) : nullptr;
    return d ? d->content_h : 0;
}

void host_update_metrics(HWND host)
{
    HostData* d = host ? reinterpret_cast<HostData*>(GetWindowLongPtrW(host, GWLP_USERDATA)) : nullptr;
    if (!d) return;
    RECT rc;
    GetClientRect(host, &rc);
    int H = rc.bottom - rc.top;
    int bottom = 0;
    for (const DecorItem& it : d->decor) {
        if (it.rc.bottom > bottom) bottom = it.rc.bottom;
    }
    struct Ctx {
        HWND host;
        int bottom;
    } ctx{host, bottom};
    EnumChildWindows(host, [](HWND child, LPARAM lp) -> BOOL {
        Ctx* c = reinterpret_cast<Ctx*>(lp);
        RECT r;
        if (GetWindowRect(child, &r)) {
            MapWindowPoints(nullptr, c->host, reinterpret_cast<POINT*>(&r), 2);
            if (r.bottom > c->bottom) c->bottom = r.bottom;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    if (ctx.bottom > H) {
        d->content_h = ctx.bottom + scale_px(8);
    } else {
        d->content_h = H;
    }
    int max_scroll = d->content_h > H ? d->content_h - H : 0;
    if (d->scroll_y > max_scroll) d->scroll_y = max_scroll;
    if (d->scroll_y < 0) d->scroll_y = 0;
}

void host_repaint_all(HWND host)
{
    if (!host) return;
    RedrawWindow(host, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void host_relayout_page(HWND host)
{
    HWND parent = host ? GetParent(host) : nullptr;
    if (parent) SendMessageW(parent, kMsgHostRelayout, 0, reinterpret_cast<LPARAM>(host));
}

} // namespace fl
