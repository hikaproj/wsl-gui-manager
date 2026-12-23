// WSL GUI Manager - Native Windows control toolkit (standard controls, GDI drawing)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>

#include <string>
#include <vector>

#include "../core/theme.h"

namespace fl {

// ---------------------------------------------------------------------------
// Control window classes. Buttons and check boxes use the real Win32 system
// class (WC_BUTTONW) with ComCtl v6 visual styles from the manifest, so hover,
// focus, pressed and checked states come from Windows itself.
constexpr const wchar_t* kButtonClass = L"BUTTON";
constexpr const wchar_t* kToggleClass = L"BUTTON";
constexpr const wchar_t* kHostClass = L"FluentPageHost";

// ---------------------------------------------------------------------------
// Control messages (kept for source compatibility with earlier versions)
constexpr UINT kMsgButtonStyle = WM_APP + 101; // WPARAM = BtnStyle
constexpr UINT kMsgButtonIcon = WM_APP + 102;  // WPARAM = Icon (stored, no custom paint)
constexpr UINT kMsgButtonAccent = WM_APP + 103;
constexpr UINT kMsgHostRelayout = WM_APP + 120; // sent to the window owning a page host after scrolling

enum class BtnStyle { Secondary = 0, Primary, Subtle, Danger };

enum Icon {
    ICON_NONE = 0,
    ICON_DASHBOARD,
    ICON_INSTALL,
    ICON_TRANSFER,
    ICON_TEMPLATES,
    ICON_MOUNT,
    ICON_CONFIG,
    ICON_SYSTEM,
    ICON_SETTINGS,
    ICON_THEME,
    ICON_SUN,
    ICON_MOON,
    ICON_TERMINAL,
    ICON_FOLDER,
    ICON_MORE,
    ICON_PLAY,
    ICON_STOP,
    ICON_COPY,
    ICON_CLEAR,
    ICON_CHEVRON_DOWN,
    ICON_CHEVRON_UP,
    ICON_REFRESH,
    ICON_PLUS,
    ICON_SEARCH,
    ICON_CHECK,
    ICON_DOT,
    ICON_INFO,
    ICON_WARNING,
    ICON_EXTERNAL,
    ICON_CIRCLE,
};

enum TextFlags {
    TF_LEFT = 0,
    TF_CENTER = 1,
    TF_RIGHT = 2,
    TF_VCENTER = 4,
    TF_ELLIPSIS = 8,
    TF_WRAP = 16,
};

enum FontKind {
    FK_BODY = 0,
    FK_BODY_BOLD,
    FK_CAPTION,
    FK_SECTION,
    FK_HEADING,
    FK_MONO,
    FK_MONO_SMALL,
    FK_TITLE,
};

struct Palette {
    COLORREF window = 0;
    COLORREF sidebar = 0;
    COLORREF sidebarBorder = 0;
    COLORREF surface = 0;
    COLORREF surfaceAlt = 0;
    COLORREF border = 0;
    COLORREF borderStrong = 0;
    COLORREF text = 0;
    COLORREF textSecondary = 0;
    COLORREF textMuted = 0;
    COLORREF accent = 0;
    COLORREF accentHover = 0;
    COLORREF accentPressed = 0;
    COLORREF accentText = 0;
    COLORREF accentSoft = 0;
    COLORREF hover = 0;
    COLORREF pressed = 0;
    COLORREF danger = 0;
    COLORREF dangerHover = 0;
    COLORREF dangerText = 0;
    COLORREF success = 0;
    COLORREF warning = 0;
    COLORREF inputBg = 0;
    COLORREF logBg = 0;
    COLORREF selectedBg = 0;
    COLORREF scrollbar = 0;
    COLORREF scrollbarHover = 0;
    COLORREF pillNeutralBg = 0;
    COLORREF pillNeutralText = 0;
    COLORREF pillAccentBg = 0;
    COLORREF pillSuccessBg = 0;
    COLORREF pillSuccessText = 0;
    COLORREF pillDangerBg = 0;
    COLORREF pillDangerText = 0;
    COLORREF divider = 0;
};

struct FontSet {
    HFONT body = nullptr;
    HFONT bodyBold = nullptr;
    HFONT caption = nullptr;
    HFONT section = nullptr;
    HFONT heading = nullptr;
    HFONT title = nullptr;
    HFONT mono = nullptr;
    HFONT monoSmall = nullptr;
};

// ---------------------------------------------------------------------------
// Lifecycle
void init(HINSTANCE inst);
void shutdown();
void set_theme_mode(wsltheme::Mode mode);
wsltheme::Mode theme_mode();
void refresh_system_state(); // re-read Windows light/dark + accent color
bool system_dark();
bool is_dark();
const Palette& palette();
void rebuild_fonts(int dpi);
const FontSet& fonts();
HFONT font_for_kind(int kind);
void apply_window_chrome(HWND hwnd);
void apply_control_theme(HWND ctrl);
void apply_theme_recursive(HWND root);
void apply_font_to_control(HWND ctrl);
void set_font_kind(HWND ctrl, int kind);
int get_font_kind(HWND ctrl);
void set_muted(HWND ctrl, bool muted);
bool is_muted(HWND ctrl);
HBRUSH ctl_color(HDC hdc, HWND ctrl, UINT msg);
HBRUSH window_brush();
int scale_px(int px);

// ---------------------------------------------------------------------------
// Text metrics (font based; prevents clipped digits and labels at any DPI)
int text_width(HDC hdc, const std::wstring& s, HFONT font);
int text_height(HDC hdc, HFONT font); // line height (tmHeight + tmExternalLeading)
int line_height(HFONT font);
int line_height_kind(int kind);
int wrapped_text_height(const std::wstring& s, int width, HFONT font);

// ---------------------------------------------------------------------------
// Plain GDI drawing helpers. Every offscreen bitmap is filled with FillRect
// before any of these draw into it; nothing relies on transparent pixels.
COLORREF blend(COLORREF a, COLORREF b, int b_percent);
void gdi_fill(HDC dc, const RECT& rc, COLORREF color);
void gdi_frame(HDC dc, const RECT& rc, COLORREF color, int width = 1);
void gdi_round_fill(HDC dc, const RECT& rc, int radius, COLORREF fill, COLORREF border, int border_width = 1);
void gdi_draw_text(HDC dc, const std::wstring& s, const RECT& rc, HFONT font, COLORREF color, UINT flags);

// ---------------------------------------------------------------------------
// Standard control helpers
void set_button_style(HWND btn, BtnStyle style);
void set_button_icon(HWND btn, Icon icon);
void toggle_set(HWND toggle, bool checked);
bool toggle_get(HWND toggle);
void host_relayout_page(HWND host);

// Page host (scrollable body container) API
void host_decor_reset(HWND host);
void host_decor_card(HWND host, int x, int y, int w, int h);
void host_decor_card_accent(HWND host, int x, int y, int w, int h);
void host_decor_round(HWND host, int x, int y, int w, int h); // plain surface card
void host_scroll_by(HWND host, int delta);
int host_scroll_y(HWND host);
void host_set_scroll_y(HWND host, int y);
int host_content_height(HWND host);
void host_clear_decor(HWND host);
void host_repaint_all(HWND host);
void host_update_metrics(HWND host);

} // namespace fl
