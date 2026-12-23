// WSL GUI Manager - Win32 UI utility helpers (Fluent themed controls)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

#include <string>
#include <vector>

#include "fluent.h"
#include <initializer_list>

// UTF-8 <-> UTF-16 conversion
std::wstring widen(const std::string& s);
std::string narrow(const std::wstring& w);

// Resource helpers
std::wstring get_window_text_w(HWND h);
std::string get_text(HWND h);
void set_text(HWND h, const std::string& utf8);
void set_text_w(HWND h, const std::wstring& text);

// DPI scaled pixel
int S(int px);

// Parent used by control factories while a page is being built (the page host),
// or the main window outside page creation.
extern HWND g_build_parent;

// Control factories (registered into the page currently being built)
HWND make_static(HWND parent, int id, const std::string& text, bool bold = false);
HWND make_section(HWND parent, int id, const std::string& text);
HWND make_caption(HWND parent, int id, const std::string& text);
HWND make_heading(HWND parent, int id, const std::string& text);
HWND make_button(HWND parent, int id, const std::string& text, int style = BS_PUSHBUTTON);
HWND make_button_style(HWND parent, int id, const std::string& text, fl::BtnStyle style);
HWND make_check(HWND parent, int id, const std::string& text);
HWND make_edit(HWND parent, int id, const std::string& text = std::string(), bool multiline = false,
               bool readonly = false, bool mono = false);
HWND make_combo(HWND parent, int id, bool editable = false);
HWND make_list(HWND parent, int id);

// Register a control with the page being built (when building_page >= 0).
extern int g_building_page;
void register_page_control(HWND hwnd, int page);

// List view helpers
void lv_set_columns(HWND lv, const std::vector<std::pair<std::string, int>>& cols);
void lv_clear(HWND lv);
int lv_add_row(HWND lv, const std::vector<std::string>& cols, LPARAM data = 0);
int lv_selected(HWND lv);
void lv_ensure_visible(HWND lv, int index);
void lv_set_columns_widths(HWND lv, const std::vector<int>& widths);

// Combo helpers
void combo_reset(HWND combo);
void combo_add(HWND combo, const std::string& utf8);
void combo_set(HWND combo, const std::string& utf8);
int combo_selected(HWND combo); // -1 when nothing selected
void combo_set_index(HWND combo, int idx);
std::string combo_text(HWND combo);

// File dialogs (return false when cancelled)
bool open_file_dialog(HWND owner, const std::string& filter_pairs, const std::string& title, std::string* out_path,
                      const std::string& initial_dir = std::string());
bool save_file_dialog(HWND owner, const std::string& filter_pairs, const std::string& title, const std::string& default_name,
                      const std::string& default_ext, std::string* out_path);
bool browse_folder(HWND owner, const std::string& title, std::string* out_path);

// Clipboard
void set_clipboard_text(const std::string& utf8);

// Shell helpers
void open_in_explorer(const std::string& path_or_wsl_path);
void open_wsl_explorer(const std::string& distro);

// Simple message boxes (UTF-8)
void msg_info(HWND parent, const std::string& text, const std::string& title);
void msg_error(HWND parent, const std::string& text, const std::string& title);
bool confirm_box(HWND parent, const std::string& text, const std::string& title);

// Measure text width with the given font
int measure_text_width(HWND hwnd, const std::string& utf8, HFONT font);

// ---------------------------------------------------------------------------
// Font-metric helpers: every row, label and button height derives from the
// real GDI font metrics, so digits and text are never clipped at any DPI or
// in any language.
int ui_body_line_h();
int ui_caption_line_h();
int ui_section_line_h();
int ui_heading_line_h();
int ui_button_h();
int ui_field_h();
int line_h_for(HWND ctrl);
int text_w_for(HWND ctrl, const std::string& utf8);
int wrap_h_for(HWND ctrl, int width);
int checkbox_h(HWND chk, int width);
int button_w_fit(HWND btn, int min_w = 0);
int max_label_width(const std::vector<HWND>& labels, int min_w = 0);
void move_label(HWND lbl, int x, int row_y, int row_h, int w);

// Flow layout for buttons: places buttons left to right starting at x, wrapping at max_x.
// Returns the y position below the last row.
int flow_buttons(HWND parent, const std::vector<HWND>& buttons, int x, int y, int max_x, int row_h, int gap_x, int gap_y);

// Modal input prompt (single line). Returns false when cancelled.
bool prompt_input(HWND parent, const std::string& title, const std::string& label, std::string* value);
