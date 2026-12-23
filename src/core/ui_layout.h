// WSL GUI Manager - pure layout geometry for the Fluent frame (unit tested)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <vector>

namespace uilayout {

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    int right() const { return x + w; }
    int bottom() const { return y + h; }
    bool empty() const { return w <= 0 || h <= 0; }
    bool intersects(const Rect& o) const
    {
        if (empty() || o.empty()) return false;
        return x < o.right() && o.x < right() && y < o.bottom() && o.y < bottom();
    }
    bool contains(int px, int py) const { return px >= x && py >= y && px < right() && py < bottom(); }
};

int scale_px(int px, int dpi);

struct FrameLayout {
    int sidebar_w = 0;
    Rect header;  // page title / subtitle / header action buttons
    Rect body;    // page host window
    Rect dock;    // command preview + log panel
};

// Computes the shell layout for a client area of width x height at the given DPI.
FrameLayout frame_layout(int width, int height, int dpi, bool dock_expanded, bool compact_sidebar);

// Sidebar: navigation items (8 pages), theme button and status area, relative to the client area.
Rect sidebar_nav_item(int sidebar_w, int height, int index, int dpi);
Rect sidebar_app_area(int sidebar_w, int dpi);
Rect sidebar_theme_button(int sidebar_w, int height, int dpi);
Rect sidebar_status_area(int sidebar_w, int height, int dpi);
constexpr int kNavItemCount = 8;

// Four KPI cards: 4 columns when wide enough, otherwise 2 x 2.
std::vector<Rect> kpi_rects(int x, int y, int width, int dpi, int gap, int height);
int kpi_total_height(int width, int dpi, int gap, int height);

// Action buttons on the right side of a distribution card row.
struct DistroActionRects {
    Rect terminal;
    Rect toggle;
    Rect folder;
    Rect more;
};
DistroActionRects distro_action_rects(const Rect& card, int dpi);
int distro_card_height(int dpi);

} // namespace uilayout
