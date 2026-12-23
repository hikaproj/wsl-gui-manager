// WSL GUI Manager - Fluent Design UI toolkit implementation
// Copyright (c) 2026 Hikaproj - MIT License
#include "fluent.h"
#include "ui_util.h"

#include <windowsx.h>
#include <uxtheme.h>

#include <cmath>
#include <cstring>
#include <cwchar>

namespace fl {

namespace {

ULONG_PTR g_gdi_token = 0;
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
bool g_ux_applied = false;

HFONT create_font(const wchar_t* face, int pt, int weight)
{
    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(pt, g_dpi, 72);
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
    lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    wcsncpy(lf.lfFaceName, face, LF_FACESIZE - 1);
    return CreateFontIndirectW(&lf);
}

struct EnumFaceCtx {
    const wchar_t* name;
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
    EnumFaceCtx ctx{name, false};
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
        list = {L"Yu Gothic UI", L"Segoe UI Variable Text", L"Meiryo UI", L"Segoe UI"};
    } else if (primary == 0x04) { // Chinese
        list = {L"Microsoft YaHei UI", L"Segoe UI Variable Text", L"Segoe UI"};
    } else if (primary == 0x12) { // Korean
        list = {L"Malgun Gothic", L"Segoe UI Variable Text", L"Segoe UI"};
    } else {
        list = {L"Segoe UI Variable Text", L"Segoe UI"};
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
        l.border = RGB(229, 229, 229);
        l.borderStrong = RGB(207, 207, 207);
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
    if (!p_SetPreferredAppMode || g_ux_applied) return;
    int pref = 1; // AllowDark: let Windows choose for system mode
    if (g_mode == wsltheme::Mode::Dark) pref = 2;       // ForceDark
    else if (g_mode == wsltheme::Mode::Light) pref = 3; // ForceLight
    p_SetPreferredAppMode(pref);
    if (p_FlushMenuThemes) p_FlushMenuThemes();
    g_ux_applied = true;
}

void maybe_apply_dark_to_window(HWND hwnd)
{
    if (p_AllowDarkModeForWindow) p_AllowDarkModeForWindow(hwnd, g_dark ? TRUE : FALSE);
    wchar_t cls[64] = {0};
    GetClassNameW(hwnd, cls, 63);
    if (wcscmp(cls, L"Edit") == 0 || wcscmp(cls, L"ComboBox") == 0 || wcscmp(cls, L"ComboBoxEx32") == 0) {
        SetWindowTheme(hwnd, g_dark ? L"DarkMode_CFD" : nullptr, nullptr);
    } else if (wcscmp(cls, WC_LISTVIEWW) == 0) {
        SetWindowTheme(hwnd, g_dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        ListView_SetBkColor(hwnd, g_pal.surface);
        ListView_SetTextBkColor(hwnd, g_pal.surface);
        ListView_SetTextColor(hwnd, g_pal.text);
        if (g_dark) {
            HWND hdr = ListView_GetHeader(hwnd);
            if (hdr) {
                SetWindowTheme(hdr, L"DarkMode_ItemsView", nullptr);
                if (p_AllowDarkModeForWindow) p_AllowDarkModeForWindow(hdr, TRUE);
            }
        }
        InvalidateRect(hwnd, nullptr, TRUE);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

// ---------------------------------------------------------------------------
// Button control

struct BtnData {
    std::wstring text;
    BtnStyle style = BtnStyle::Secondary;
    Icon icon = ICON_NONE;
    bool hover = false;
    bool pressed = false;
    bool focused = false;
    HFONT font = nullptr;
};

constexpr const wchar_t* kPropFontKind = L"fl_font_kind";
constexpr const wchar_t* kPropMuted = L"fl_muted";
constexpr const wchar_t* kPropLog = L"fl_log";

void btn_click(HWND hwnd)
{
    HWND parent = GetParent(hwnd);
    int id = GetDlgCtrlID(hwnd);
    if (parent) {
        SendMessageW(parent, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), reinterpret_cast<LPARAM>(hwnd));
    }
}

LRESULT CALLBACK button_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    BtnData* d = reinterpret_cast<BtnData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_NCCREATE: {
        d = new BtnData();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_NCDESTROY: {
        delete d;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_SETTEXT: {
        if (d && lp) d->text = reinterpret_cast<const wchar_t*>(lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return TRUE;
    }
    case WM_GETTEXT: {
        if (!d) return 0;
        size_t n = static_cast<size_t>(wp);
        if (lp == 0 || n == 0) return 0;
        wcsncpy(reinterpret_cast<wchar_t*>(lp), d->text.c_str(), n - 1);
        reinterpret_cast<wchar_t*>(lp)[n - 1] = L'\0';
        return static_cast<LRESULT>(wcslen(reinterpret_cast<wchar_t*>(lp)));
    }
    case WM_GETTEXTLENGTH:
        return d ? static_cast<LRESULT>(d->text.size()) : 0;
    case kMsgButtonStyle:
        if (d) d->style = static_cast<BtnStyle>(wp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case kMsgButtonIcon:
        if (d) d->icon = static_cast<Icon>(wp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_SETFONT:
        if (d) d->font = reinterpret_cast<HFONT>(wp);
        if (LOWORD(lp)) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_GETFONT:
        return d ? reinterpret_cast<LRESULT>(d->font) : 0;
    case WM_GETDLGCODE:
        return DLGC_BUTTON | DLGC_WANTCHARS;
    case WM_ENABLE:
        InvalidateRect(hwnd, nullptr, FALSE);
        break;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        if (d) d->focused = (msg == WM_SETFOCUS);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEMOVE: {
        if (!d) break;
        if (!d->hover) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            d->hover = true;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (d->pressed) {
            POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            RECT rc;
            GetClientRect(hwnd, &rc);
            InvalidateRect(hwnd, nullptr, FALSE);
            (void)pt;
            (void)rc;
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        if (d) {
            d->hover = false;
            d->pressed = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (d && IsWindowEnabled(hwnd)) {
            d->pressed = true;
            SetCapture(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (d && d->pressed) {
            d->pressed = false;
            if (GetCapture() == hwnd) ReleaseCapture();
            RECT rc;
            GetClientRect(hwnd, &rc);
            POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            InvalidateRect(hwnd, nullptr, FALSE);
            if (PtInRect(&rc, pt) && IsWindowEnabled(hwnd)) btn_click(hwnd);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (d && d->pressed) {
            d->pressed = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && IsWindowEnabled(hwnd)) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_KEYDOWN:
        if ((wp == VK_SPACE || wp == VK_RETURN) && IsWindowEnabled(hwnd)) {
            btn_click(hwnd);
            return 0;
        }
        break;
    case WM_PAINT: {
        if (!d) break;
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        if (w <= 0 || h <= 0) {
            EndPaint(hwnd, &ps);
            return 0;
        }
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, w, h);
        HGDIOBJ oldbmp = SelectObject(mem, bmp);
        {
            Gdiplus::Graphics g(mem);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const Palette& p = palette();
            bool enabled = IsWindowEnabled(hwnd) != FALSE;
            float radius = static_cast<float>(scale_px(4));
            Gdiplus::Color fill = col(p.surface);
            Gdiplus::Color border = col(p.borderStrong);
            Gdiplus::Color textc = col(p.text);
            Gdiplus::Color iconc = textc;
            switch (d->style) {
            case BtnStyle::Primary:
                fill = col(enabled ? (d->pressed ? p.accentPressed : d->hover ? p.accentHover : p.accent)
                                   : blend(p.accent, p.window, 62));
                border = fill;
                textc = col(enabled ? p.accentText : p.textMuted);
                iconc = textc;
                break;
            case BtnStyle::Danger:
                fill = col(enabled ? (d->pressed ? blend(p.danger, RGB(0, 0, 0), 25)
                                                 : d->hover ? p.dangerHover : p.danger)
                                   : blend(p.danger, p.window, 62));
                border = fill;
                textc = col(enabled ? p.dangerText : p.textMuted);
                iconc = textc;
                break;
            case BtnStyle::Subtle:
                if (enabled && d->pressed) fill = col(p.pressed);
                else if (enabled && d->hover) fill = col(p.hover);
                else fill = col(p.surface, 0);
                border = col(p.surface, 0);
                textc = col(enabled ? p.text : p.textMuted);
                iconc = textc;
                break;
            case BtnStyle::Secondary:
            default:
                if (!enabled) {
                    fill = col(blend(p.surface, p.window, 55));
                    border = col(p.border);
                    textc = col(p.textMuted);
                } else if (d->pressed) {
                    fill = col(p.pressed);
                    border = col(p.borderStrong);
                } else if (d->hover) {
                    fill = col(p.hover);
                    border = col(p.borderStrong);
                }
                iconc = textc;
                break;
            }
            fill_round(g, 0.5f, 0.5f, static_cast<float>(w) - 1.0f, static_cast<float>(h) - 1.0f, radius, fill);
            if (d->style == BtnStyle::Secondary) {
                stroke_round(g, 0.5f, 0.5f, static_cast<float>(w) - 1.0f, static_cast<float>(h) - 1.0f, radius, border, 1.0f);
            }
            if (d->focused && enabled) {
                stroke_round(g, 1.5f, 1.5f, static_cast<float>(w) - 3.0f, static_cast<float>(h) - 3.0f, radius,
                             col(p.accent), 1.5f);
            }
            HFONT f = d->font ? d->font : fonts().body;
            if (d->style == BtnStyle::Primary) f = fonts().bodyBold;
            float pad = static_cast<float>(scale_px(12));
            float icon_size = static_cast<float>(scale_px(16));
            float gap = d->icon != ICON_NONE ? static_cast<float>(scale_px(6)) : 0.0f;
            int tw = d->text.empty() ? 0 : text_width(mem, d->text, f);
            float total = static_cast<float>(tw) + (d->icon != ICON_NONE ? icon_size + gap : 0.0f);
            float start_x = (static_cast<float>(w) - total) / 2.0f;
            if (start_x < pad * 0.5f) start_x = pad * 0.5f;
            if (d->icon != ICON_NONE) {
                draw_icon(g, d->icon, start_x, (static_cast<float>(h) - icon_size) / 2.0f, icon_size, iconc, 1.7f);
                start_x += icon_size + gap;
            }
            if (!d->text.empty()) {
                Gdiplus::RectF tr(start_x, 0.0f, static_cast<float>(w) - start_x - pad, static_cast<float>(h));
                text(g, mem, d->text, tr, f, textc, TF_LEFT | TF_VCENTER | TF_ELLIPSIS);
            }
        }
        BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldbmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_NCHITTEST:
        return HTCLIENT;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Toggle switch control

struct ToggleData {
    std::wstring text;
    bool checked = false;
    bool hover = false;
    bool focused = false;
    HFONT font = nullptr;
};

void toggle_click(HWND hwnd)
{
    HWND parent = GetParent(hwnd);
    int id = GetDlgCtrlID(hwnd);
    if (parent) {
        SendMessageW(parent, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), reinterpret_cast<LPARAM>(hwnd));
    }
}

LRESULT CALLBACK toggle_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    ToggleData* d = reinterpret_cast<ToggleData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_NCCREATE: {
        d = new ToggleData();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_NCDESTROY:
        delete d;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return DefWindowProcW(hwnd, msg, wp, lp);
    case WM_ERASEBKGND:
        return 1;
    case WM_SETTEXT:
        if (d && lp) d->text = reinterpret_cast<const wchar_t*>(lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return TRUE;
    case WM_GETTEXT: {
        if (!d || !lp || wp == 0) return 0;
        size_t n = static_cast<size_t>(wp);
        wcsncpy(reinterpret_cast<wchar_t*>(lp), d->text.c_str(), n - 1);
        reinterpret_cast<wchar_t*>(lp)[n - 1] = L'\0';
        return static_cast<LRESULT>(wcslen(reinterpret_cast<wchar_t*>(lp)));
    }
    case WM_GETTEXTLENGTH:
        return d ? static_cast<LRESULT>(d->text.size()) : 0;
    case BM_GETCHECK:
        return (d && d->checked) ? BST_CHECKED : BST_UNCHECKED;
    case BM_SETCHECK:
        if (d) {
            d->checked = (wp == BST_CHECKED);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_SETFONT:
        if (d) d->font = reinterpret_cast<HFONT>(wp);
        if (LOWORD(lp)) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_GETFONT:
        return d ? reinterpret_cast<LRESULT>(d->font) : 0;
    case WM_GETDLGCODE:
        return DLGC_BUTTON | DLGC_WANTCHARS;
    case WM_ENABLE:
        InvalidateRect(hwnd, nullptr, FALSE);
        break;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        if (d) d->focused = (msg == WM_SETFOCUS);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEMOVE:
        if (d && !d->hover) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            d->hover = true;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        if (d) {
            d->hover = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (d && IsWindowEnabled(hwnd)) {
            d->checked = !d->checked;
            InvalidateRect(hwnd, nullptr, FALSE);
            toggle_click(hwnd);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && IsWindowEnabled(hwnd)) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_KEYDOWN:
        if (wp == VK_SPACE && IsWindowEnabled(hwnd) && d) {
            d->checked = !d->checked;
            InvalidateRect(hwnd, nullptr, FALSE);
            toggle_click(hwnd);
            return 0;
        }
        break;
    case WM_PAINT: {
        if (!d) break;
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        if (w <= 0 || h <= 0) {
            EndPaint(hwnd, &ps);
            return 0;
        }
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, w, h);
        HGDIOBJ oldbmp = SelectObject(mem, bmp);
        {
            Gdiplus::Graphics g(mem);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const Palette& p = palette();
            bool enabled = IsWindowEnabled(hwnd) != FALSE;
            float tw = static_cast<float>(scale_px(38));
            float th = static_cast<float>(scale_px(20));
            float ty = (static_cast<float>(h) - th) / 2.0f;
            float radius = th / 2.0f;
            float knob = th - static_cast<float>(scale_px(6));
            float ky = ty + static_cast<float>(scale_px(3));
            if (d->checked) {
                Gdiplus::Color track = col(enabled ? (d->hover ? p.accentHover : p.accent) : blend(p.accent, p.window, 62));
                fill_round(g, 0.0f, ty, tw, th, radius, track);
                if (d->focused) {
                    stroke_round(g, -2.0f, ty - 2.0f, tw + 4.0f, th + 4.0f, radius + 2.0f, col(p.accent), 1.5f);
                }
                Gdiplus::Color knobc = col(enabled ? RGB(255, 255, 255) : p.textMuted);
                Gdiplus::SolidBrush kb(knobc);
                g.FillEllipse(&kb, tw - knob - static_cast<float>(scale_px(3)), ky, knob, knob);
            } else {
                Gdiplus::Color track_border = col(enabled ? p.borderStrong : p.border);
                fill_round(g, 0.75f, ty + 0.75f, tw - 1.5f, th - 1.5f, radius, col(enabled ? p.surfaceAlt : p.surface));
                stroke_round(g, 0.75f, ty + 0.75f, tw - 1.5f, th - 1.5f, radius, track_border, 1.5f);
                if (d->focused) {
                    stroke_round(g, -2.0f, ty - 2.0f, tw + 4.0f, th + 4.0f, radius + 2.0f, col(p.accent), 1.5f);
                }
                Gdiplus::SolidBrush kb(col(enabled ? p.textMuted : blend(p.textMuted, p.window, 45)));
                g.FillEllipse(&kb, static_cast<float>(scale_px(3)), ky, knob, knob);
            }
            HFONT f = d->font ? d->font : fonts().body;
            float tx = tw + static_cast<float>(scale_px(10));
            Gdiplus::RectF tr(tx, 0.0f, static_cast<float>(w) - tx, static_cast<float>(h));
            text(g, mem, d->text, tr, f, col(enabled ? p.text : p.textMuted), TF_LEFT | TF_VCENTER | TF_ELLIPSIS);
        }
        BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldbmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Scrollable page host

struct DecorItem {
    int kind = 0; // 0 = normal card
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
        Gdiplus::Graphics g(mem);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        const Palette& p = palette();
        g.Clear(col(p.window));
        float radius = static_cast<float>(scale_px(8));
        if (d) {
            for (const DecorItem& it : d->decor) {
                Gdiplus::RectF r(static_cast<float>(it.rc.left), static_cast<float>(it.rc.top),
                                 static_cast<float>(it.rc.right - it.rc.left),
                                 static_cast<float>(it.rc.bottom - it.rc.top));
                if (r.Width <= 1 || r.Height <= 1) continue;
                fill_round(g, r.X, r.Y, r.Width, r.Height, radius, col(p.surface));
                stroke_round(g, r.X + 0.5f, r.Y + 0.5f, r.Width - 1.0f, r.Height - 1.0f, radius, col(p.border), 1.0f);
            }
            ScrollMetrics m = scroll_metrics(hwnd, d);
            if (m.visible) {
                fill_round(g, static_cast<float>(m.track_x), static_cast<float>(m.track_y), static_cast<float>(m.track_w),
                           static_cast<float>(m.track_h), static_cast<float>(m.track_w) / 2.0f, col(p.border, 90));
                fill_round(g, static_cast<float>(m.track_x), static_cast<float>(m.thumb_y), static_cast<float>(m.track_w),
                           static_cast<float>(m.thumb_h), static_cast<float>(m.track_w) / 2.0f, col(p.scrollbar));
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
// Icon paths

struct PathBuilder {
    Gdiplus::GraphicsPath path;
    float ox = 0, oy = 0, k = 1;
    void move(float x, float y) { path.StartFigure(); path.AddLine(ox + x * k, oy + y * k, ox + x * k, oy + y * k); last_x = x; last_y = y; has = true; }
    void line(float x, float y)
    {
        if (!has) {
            move(x, y);
            return;
        }
        path.AddLine(ox + last_x * k, oy + last_y * k, ox + x * k, oy + y * k);
        last_x = x;
        last_y = y;
    }
    void poly(std::initializer_list<Gdiplus::PointF> pts)
    {
        std::vector<Gdiplus::PointF> v;
        for (const auto& p : pts) v.emplace_back(ox + p.X * k, oy + p.Y * k);
        if (v.size() >= 2) path.AddLines(v.data(), static_cast<INT>(v.size()));
    }
    void end() { path.CloseFigure(); has = false; }
    void rect(float x, float y, float w, float h)
    {
        path.StartFigure();
        path.AddRectangle(Gdiplus::RectF(ox + x * k, oy + y * k, w * k, h * k));
        path.CloseFigure();
    }
    void ellipse(float x, float y, float w, float h)
    {
        path.StartFigure();
        path.AddEllipse(ox + x * k, oy + y * k, w * k, h * k);
    }
    void arc(float x, float y, float w, float h, float start, float sweep)
    {
        path.StartFigure();
        path.AddArc(ox + x * k, oy + y * k, w * k, h * k, start, sweep);
    }
    float last_x = 0, last_y = 0;
    bool has = false;
};

} // namespace

// ---------------------------------------------------------------------------
// Public functions

int scale_px(int px)
{
    return (px * g_dpi + 48) / 96;
}

Gdiplus::Color col(COLORREF c, BYTE alpha)
{
    return Gdiplus::Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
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

void fill_round(Gdiplus::Graphics& g, float x, float y, float w, float h, float r, const Gdiplus::Color& c)
{
    if (w <= 0 || h <= 0) return;
    float maxr = (w < h ? w : h) / 2.0f;
    if (r > maxr) r = maxr;
    if (r <= 0.1f) {
        Gdiplus::SolidBrush br(c);
        g.FillRectangle(&br, x, y, w, h);
        return;
    }
    float d = r * 2.0f;
    Gdiplus::GraphicsPath path;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
    Gdiplus::SolidBrush br(c);
    g.FillPath(&br, &path);
}

void stroke_round(Gdiplus::Graphics& g, float x, float y, float w, float h, float r, const Gdiplus::Color& c, float sw)
{
    if (w <= 0 || h <= 0) return;
    float maxr = (w < h ? w : h) / 2.0f;
    if (r > maxr) r = maxr;
    if (sw < 1.0f) sw = 1.0f;
    Gdiplus::Pen pen(c, sw);
    if (r <= 0.1f) {
        g.DrawRectangle(&pen, x, y, w, h);
        return;
    }
    float d = r * 2.0f;
    Gdiplus::GraphicsPath path;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
    g.DrawPath(&pen, &path);
}

void fill_rect(Gdiplus::Graphics& g, float x, float y, float w, float h, const Gdiplus::Color& c)
{
    Gdiplus::SolidBrush br(c);
    g.FillRectangle(&br, x, y, w, h);
}

void text(Gdiplus::Graphics& g, HDC hdc, const std::wstring& s, const Gdiplus::RectF& r, HFONT font, const Gdiplus::Color& color,
          int flags)
{
    if (!font || s.empty()) return;
    LOGFONTW lf{};
    if (GetObjectW(font, sizeof(lf), &lf) == 0) return;
    Gdiplus::Font f(hdc, &lf);
    if (f.GetLastStatus() != Gdiplus::Ok) return;
    Gdiplus::StringFormat fmt;
    fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoClip |
                       ((flags & TF_WRAP) ? 0 : Gdiplus::StringFormatFlagsNoWrap));
    if (flags & TF_ELLIPSIS) fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    int align = flags & 3;
    fmt.SetAlignment(align == TF_CENTER ? Gdiplus::StringAlignmentCenter
                                        : align == TF_RIGHT ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentNear);
    if (flags & TF_VCENTER) fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush br(color);
    g.DrawString(s.c_str(), static_cast<INT>(s.size()), &f, r, &fmt, &br);
}

int text_width(HDC hdc, const std::wstring& s, HFONT font)
{
    if (!hdc || s.empty()) return 0;
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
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
    return tm.tmHeight;
}

void draw_icon(Gdiplus::Graphics& g, Icon icon, float x, float y, float size, const Gdiplus::Color& c, float sw)
{
    if (icon == ICON_NONE || size <= 0) return;
    float k = size / 24.0f;
    float penW = sw * k * 1.15f;
    if (penW < 1.2f) penW = 1.2f;
    Gdiplus::Pen pen(c, penW);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    auto P = [&](PathBuilder& b) {
        b.ox = x;
        b.oy = y;
        b.k = k;
    };
    switch (icon) {
    case ICON_DASHBOARD: {
        PathBuilder b;
        P(b);
        b.rect(3.5f, 3.5f, 7, 7);
        b.rect(13.5f, 3.5f, 7, 7);
        b.rect(3.5f, 13.5f, 7, 7);
        b.rect(13.5f, 13.5f, 7, 7);
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_INSTALL: {
        PathBuilder b;
        P(b);
        b.poly({{12, 3}, {12, 15}});
        b.poly({{7, 10}, {12, 15}, {17, 10}});
        b.poly({{4, 20}, {20, 20}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_TRANSFER: {
        PathBuilder b;
        P(b);
        b.poly({{4, 8}, {20, 8}});
        b.poly({{16, 4}, {20, 8}, {16, 12}});
        b.poly({{20, 16}, {4, 16}});
        b.poly({{8, 12}, {4, 16}, {8, 20}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_TEMPLATES: {
        PathBuilder b;
        P(b);
        b.poly({{12, 3}, {21, 7.5f}, {12, 12}, {3, 7.5f}, {12, 3}});
        b.poly({{3, 7.5f}, {3, 16}, {12, 20.5f}, {21, 16}, {21, 7.5f}});
        b.poly({{12, 12}, {12, 20.5f}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_MOUNT: {
        stroke_round(g, x + 3 * k, y + 5 * k, 18 * k, 14 * k, 2.5f * k, c, penW);
        PathBuilder b;
        P(b);
        b.poly({{3, 11}, {21, 11}});
        b.poly({{7, 15}, {9, 15}});
        b.poly({{13, 15}, {17, 15}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_CONFIG: {
        PathBuilder b;
        P(b);
        b.poly({{4, 7}, {7, 7}});
        b.poly({{11, 7}, {20, 7}});
        b.poly({{4, 12}, {13, 12}});
        b.poly({{17, 12}, {20, 12}});
        b.poly({{4, 17}, {8, 17}});
        b.poly({{12, 17}, {20, 17}});
        g.DrawPath(&pen, &b.path);
        Gdiplus::Pen p2(c, penW);
        g.DrawEllipse(&p2, x + 7 * k, y + 5 * k, 4 * k, 4 * k);
        g.DrawEllipse(&p2, x + 13 * k, y + 10 * k, 4 * k, 4 * k);
        g.DrawEllipse(&p2, x + 8 * k, y + 15 * k, 4 * k, 4 * k);
        break;
    }
    case ICON_SYSTEM: {
        stroke_round(g, x + 3 * k, y + 4 * k, 18 * k, 16 * k, 2.5f * k, c, penW);
        PathBuilder b;
        P(b);
        b.poly({{7, 9}, {10, 12}, {7, 15}});
        b.poly({{12, 15}, {16, 15}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_SETTINGS: {
        Gdiplus::Pen p2(c, penW);
        p2.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawEllipse(&p2, x + 8 * k, y + 8 * k, 8 * k, 8 * k);
        PathBuilder b;
        P(b);
        for (int i = 0; i < 8; ++i) {
            float a = static_cast<float>(i) * 3.14159265f / 4.0f;
            float c1 = std::cos(a), s1 = std::sin(a);
            b.poly({{12 + c1 * 5.6f, 12 + s1 * 5.6f}, {12 + c1 * 9.0f, 12 + s1 * 9.0f}});
        }
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_THEME: {
        Gdiplus::Pen p2(c, penW);
        g.DrawEllipse(&p2, x + 4 * k, y + 4 * k, 16 * k, 16 * k);
        Gdiplus::GraphicsPath pie;
        pie.AddPie(x + 4 * k, y + 4 * k, 16 * k, 16 * k, -90.0f, 180.0f);
        Gdiplus::SolidBrush sb(c);
        g.FillPath(&sb, &pie);
        break;
    }
    case ICON_SUN: {
        Gdiplus::Pen p2(c, penW);
        g.DrawEllipse(&p2, x + 8 * k, y + 8 * k, 8 * k, 8 * k);
        PathBuilder b;
        P(b);
        for (int i = 0; i < 8; ++i) {
            float a = static_cast<float>(i) * 3.14159265f / 4.0f;
            float c1 = std::cos(a), s1 = std::sin(a);
            b.poly({{12 + c1 * 6.4f, 12 + s1 * 6.4f}, {12 + c1 * 9.5f, 12 + s1 * 9.5f}});
        }
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_MOON: {
        PathBuilder b;
        P(b);
        b.arc(5, 4, 15, 15, 70, 240);
        b.path.CloseFigure();
        b.arc(9, 1, 13, 14, 300, -235);
        b.path.CloseFigure();
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_TERMINAL: {
        stroke_round(g, x + 3 * k, y + 5 * k, 18 * k, 14 * k, 2.5f * k, c, penW);
        PathBuilder b;
        P(b);
        b.poly({{7, 9.5f}, {10, 12}, {7, 14.5f}});
        b.poly({{12, 14.5f}, {16, 14.5f}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_FOLDER: {
        PathBuilder b;
        P(b);
        b.poly({{3, 6}, {9, 6}, {11, 8}, {21, 8}, {21, 19}, {3, 19}, {3, 6}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_MORE: {
        Gdiplus::SolidBrush sb(c);
        g.FillEllipse(&sb, x + 4.5f * k, y + 10.5f * k, 3 * k, 3 * k);
        g.FillEllipse(&sb, x + 10.5f * k, y + 10.5f * k, 3 * k, 3 * k);
        g.FillEllipse(&sb, x + 16.5f * k, y + 10.5f * k, 3 * k, 3 * k);
        break;
    }
    case ICON_PLAY: {
        PathBuilder b;
        P(b);
        b.poly({{7, 4.5f}, {19, 12}, {7, 19.5f}, {7, 4.5f}});
        Gdiplus::SolidBrush sb(c);
        g.FillPath(&sb, &b.path);
        break;
    }
    case ICON_STOP: {
        fill_round(g, x + 5.5f * k, y + 5.5f * k, 13 * k, 13 * k, 2.5f * k, c);
        break;
    }
    case ICON_COPY: {
        stroke_round(g, x + 8 * k, y + 8 * k, 12 * k, 12 * k, 2 * k, c, penW);
        PathBuilder b;
        P(b);
        b.poly({{5, 15}, {5, 5}, {15, 5}});
        b.poly({{5, 5}, {5, 4}, {4, 4}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_CLEAR: {
        PathBuilder b;
        P(b);
        b.poly({{4, 7}, {20, 7}});
        b.poly({{9, 7}, {9, 4}, {15, 4}, {15, 7}});
        b.poly({{6, 7}, {6, 20}, {18, 20}, {18, 7}});
        b.poly({{10, 11}, {10, 16}});
        b.poly({{14, 11}, {14, 16}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_CHEVRON_DOWN: {
        PathBuilder b;
        P(b);
        b.poly({{6, 9}, {12, 15}, {18, 9}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_CHEVRON_UP: {
        PathBuilder b;
        P(b);
        b.poly({{6, 15}, {12, 9}, {18, 15}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_REFRESH: {
        PathBuilder b;
        P(b);
        b.arc(4, 4, 16, 16, -45, 290);
        b.poly({{5, 9}, {4.6f, 5}, {8.6f, 5.6f}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_PLUS: {
        PathBuilder b;
        P(b);
        b.poly({{12, 5}, {12, 19}});
        b.poly({{5, 12}, {19, 12}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_SEARCH: {
        Gdiplus::Pen p2(c, penW);
        g.DrawEllipse(&p2, x + 3.5f * k, y + 3.5f * k, 11 * k, 11 * k);
        PathBuilder b;
        P(b);
        b.poly({{13.5f, 13.5f}, {20, 20}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_CHECK: {
        PathBuilder b;
        P(b);
        b.poly({{5, 12}, {10, 17}, {19, 7}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_DOT: {
        Gdiplus::SolidBrush sb(c);
        g.FillEllipse(&sb, x + 8 * k, y + 8 * k, 8 * k, 8 * k);
        break;
    }
    case ICON_INFO: {
        Gdiplus::Pen p2(c, penW);
        g.DrawEllipse(&p2, x + 3.5f * k, y + 3.5f * k, 17 * k, 17 * k);
        PathBuilder b;
        P(b);
        b.poly({{12, 11}, {12, 17}});
        g.DrawPath(&pen, &b.path);
        Gdiplus::SolidBrush sb(c);
        g.FillEllipse(&sb, x + 10.8f * k, y + 7 * k, 2.4f * k, 2.4f * k);
        break;
    }
    case ICON_WARNING: {
        PathBuilder b;
        P(b);
        b.poly({{12, 3.5f}, {22, 20}, {2, 20}, {12, 3.5f}});
        b.poly({{12, 9.5f}, {12, 14.2f}});
        g.DrawPath(&pen, &b.path);
        Gdiplus::SolidBrush sb(c);
        g.FillEllipse(&sb, x + 11.1f * k, y + 16.4f * k, 1.9f * k, 1.9f * k);
        break;
    }
    case ICON_EXTERNAL: {
        PathBuilder b;
        P(b);
        b.poly({{14, 4}, {20, 4}, {20, 10}});
        b.poly({{20, 4}, {11, 13}});
        b.poly({{18, 14}, {18, 20}, {4, 20}, {4, 6}, {10, 6}});
        g.DrawPath(&pen, &b.path);
        break;
    }
    case ICON_CIRCLE: {
        Gdiplus::Pen p2(c, penW);
        g.DrawEllipse(&p2, x + 4 * k, y + 4 * k, 16 * k, 16 * k);
        break;
    }
    default:
        break;
    }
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
    g_ux_applied = false;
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
    const wchar_t* ui = pick_ui_face();
    const wchar_t* mono = pick_mono_face();
    g_fonts.body = create_font(ui, 10, FW_NORMAL);
    g_fonts.bodyBold = create_font(ui, 10, FW_SEMIBOLD);
    g_fonts.caption = create_font(ui, 9, FW_NORMAL);
    g_fonts.section = create_font(ui, 14, FW_SEMIBOLD);
    g_fonts.heading = create_font(ui, 22, FW_SEMIBOLD);
    g_fonts.title = create_font(ui, 12, FW_SEMIBOLD);
    g_fonts.mono = create_font(mono, 10, FW_NORMAL);
    g_fonts.monoSmall = create_font(mono, 9, FW_NORMAL);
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
    wchar_t cls[64] = {0};
    GetClassNameW(ctrl, cls, 63);
    HFONT f = font_for_kind(get_font_kind(ctrl));
    if (wcscmp(cls, kButtonClass) == 0 || wcscmp(cls, kToggleClass) == 0) {
        f = g_fonts.body;
    }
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
        int backdrop = 2; // DWMSBT_MAINWINDOW (Mica on Windows 11; ignored elsewhere)
        p_DwmSetWindowAttribute(hwnd, 38, &backdrop, sizeof(backdrop));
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
        // Static labels paint their own solid background matching the surface they sit on
        // (parent windows use WS_CLIPCHILDREN, so parents never paint behind child controls).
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
                bool on_card = false;
                if (hd) {
                    for (const DecorItem& it : hd->decor) {
                        if (pt.x >= it.rc.left && pt.x < it.rc.right && pt.y >= it.rc.top && pt.y < it.rc.bottom) {
                            on_card = true;
                            break;
                        }
                    }
                }
                if (on_card) {
                    bg = p.surface;
                    br = g_br_surface;
                }
            }
        }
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
    case WM_CTLCOLORBTN:
        return g_br_surface;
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
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&g_gdi_token, &input, nullptr);
    load_dynamic_libs();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = button_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kButtonClass;
    RegisterClassExW(&wc);

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = toggle_proc;
    wc.lpszClassName = kToggleClass;
    RegisterClassExW(&wc);

    wc.style = 0;
    wc.lpfnWndProc = host_proc;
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
    if (g_gdi_token) {
        Gdiplus::GdiplusShutdown(g_gdi_token);
        g_gdi_token = 0;
    }
    g_inited = false;
}

// ---------------------------------------------------------------------------
// Control helpers

void set_button_style(HWND btn, BtnStyle style)
{
    if (btn) SendMessageW(btn, kMsgButtonStyle, static_cast<WPARAM>(style), 0);
}

void set_button_icon(HWND btn, Icon icon)
{
    if (btn) SendMessageW(btn, kMsgButtonIcon, static_cast<WPARAM>(icon), 0);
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
    it.kind = 0;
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

} // namespace fl
