// WSL GUI Manager - pure layout geometry for the Fluent frame
// Copyright (c) 2026 Hikaproj - MIT License
#include "ui_layout.h"

namespace uilayout {

int scale_px(int px, int dpi)
{
    if (dpi <= 0) dpi = 96;
    int v = (px * dpi + 48) / 96;
    return v < 1 ? 1 : v;
}

FrameLayout frame_layout(int width, int height, int dpi, bool dock_expanded, bool compact_sidebar)
{
    FrameLayout f;
    auto S_ = [&](int px) { return scale_px(px, dpi); };
    int sidebar_wide = compact_sidebar ? 180 : 220;
    f.sidebar_w = S_(sidebar_wide);
    int margin = S_(20);
    int top = S_(14);
    int header_h = S_(56);
    int dock_h = dock_expanded ? S_(172) : S_(56);
    int bottom_margin = S_(14);

    int content_x = f.sidebar_w + margin;
    int content_w = width - content_x - margin;
    if (content_w < S_(200)) content_w = S_(200);

    f.header.x = content_x;
    f.header.y = top;
    f.header.w = content_w;
    f.header.h = header_h;

    int dock_bottom = height - bottom_margin;
    f.dock.x = content_x;
    f.dock.w = content_w;
    f.dock.h = dock_h;
    f.dock.y = dock_bottom - dock_h;

    int body_top = top + header_h + S_(4);
    int body_bottom = f.dock.y - S_(10);
    f.body.x = content_x;
    f.body.y = body_top;
    f.body.w = content_w;
    f.body.h = body_bottom - body_top;
    if (f.body.h < 0) f.body.h = 0;
    return f;
}

Rect sidebar_app_area(int sidebar_w, int dpi)
{
    auto S_ = [&](int px) { return scale_px(px, dpi); };
    Rect r;
    r.x = S_(16);
    r.y = S_(18);
    r.w = sidebar_w - S_(32);
    r.h = S_(62);
    return r;
}

Rect sidebar_nav_item(int sidebar_w, int height, int index, int dpi)
{
    auto S_ = [&](int px) { return scale_px(px, dpi); };
    int gap = S_(2);
    int start_y = S_(100);
    int limit = sidebar_theme_button(sidebar_w, height, dpi).y - S_(8);
    int item_h = S_(40);
    int avail = (limit - start_y - gap * (kNavItemCount - 1)) / kNavItemCount;
    if (avail < item_h) item_h = avail;
    if (item_h < S_(24)) item_h = S_(24);
    Rect r;
    r.x = S_(8);
    r.y = start_y + index * (item_h + gap);
    r.w = sidebar_w - S_(16);
    r.h = item_h;
    return r;
}

Rect sidebar_theme_button(int sidebar_w, int height, int dpi)
{
    auto S_ = [&](int px) { return scale_px(px, dpi); };
    Rect r;
    r.x = S_(8);
    r.w = sidebar_w - S_(16);
    r.h = S_(34);
    r.y = height - S_(118);
    return r;
}

Rect sidebar_status_area(int sidebar_w, int height, int dpi)
{
    auto S_ = [&](int px) { return scale_px(px, dpi); };
    Rect r;
    r.x = S_(12);
    r.w = sidebar_w - S_(24);
    r.y = height - S_(78);
    r.h = S_(64);
    return r;
}

std::vector<Rect> kpi_rects(int x, int y, int width, int dpi, int gap, int height)
{
    std::vector<Rect> out;
    int cols = (width >= scale_px(660, dpi)) ? 4 : 2;
    int cw = (width - gap * (cols - 1)) / cols;
    if (cw < 1) cw = 1;
    for (int i = 0; i < 4; ++i) {
        int col = i % cols;
        int row = i / cols;
        Rect r;
        r.x = x + col * (cw + gap);
        r.y = y + row * (height + gap);
        r.w = cw;
        r.h = height;
        out.push_back(r);
    }
    return out;
}

int kpi_total_height(int width, int dpi, int gap, int height)
{
    int cols = (width >= scale_px(660, dpi)) ? 4 : 2;
    int rows = cols == 4 ? 1 : 2;
    return rows * height + (rows - 1) * gap;
}

DistroActionRects distro_action_rects(const Rect& card, int dpi)
{
    auto S_ = [&](int px) { return scale_px(px, dpi); };
    int gap = S_(6);
    int btn_h = S_(30);
    int more_w = S_(34);
    int folder_w = S_(84);
    int toggle_w = S_(86);
    int term_w = S_(92);
    int cy = card.y + (card.h - btn_h) / 2;
    int x = card.right() - S_(14);

    DistroActionRects r;
    r.more.x = x - more_w;
    r.more.y = cy;
    r.more.w = more_w;
    r.more.h = btn_h;
    x = r.more.x - gap;

    r.folder.x = x - folder_w;
    r.folder.y = cy;
    r.folder.w = folder_w;
    r.folder.h = btn_h;
    x = r.folder.x - gap;

    r.toggle.x = x - toggle_w;
    r.toggle.y = cy;
    r.toggle.w = toggle_w;
    r.toggle.h = btn_h;
    x = r.toggle.x - gap;

    r.terminal.x = x - term_w;
    r.terminal.y = cy;
    r.terminal.w = term_w;
    r.terminal.h = btn_h;
    return r;
}

int distro_card_height(int dpi)
{
    return scale_px(78, dpi);
}

} // namespace uilayout
