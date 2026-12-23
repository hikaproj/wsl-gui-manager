// WSL GUI Manager - appearance theme helpers
// Copyright (c) 2026 Hikaproj - MIT License
#include "theme.h"
#include "text_codec.h"

namespace wsltheme {

Mode parse_mode(const std::string& value, Mode fallback)
{
    std::string v = text::to_lower_ascii(text::trim(value));
    if (v == "system" || v == "auto" || v == "default") return Mode::System;
    if (v == "light") return Mode::Light;
    if (v == "dark") return Mode::Dark;
    return fallback;
}

const char* mode_code(Mode mode)
{
    switch (mode) {
    case Mode::Light: return "light";
    case Mode::Dark: return "dark";
    case Mode::System:
    default: return "system";
    }
}

const char* mode_key(Mode mode)
{
    switch (mode) {
    case Mode::Light: return "theme.light";
    case Mode::Dark: return "theme.dark";
    case Mode::System:
    default: return "theme.system";
    }
}

std::string normalize_mode(const std::string& value)
{
    return std::string(mode_code(parse_mode(value)));
}

bool resolve_dark(Mode mode, bool system_dark)
{
    switch (mode) {
    case Mode::Light: return false;
    case Mode::Dark: return true;
    case Mode::System:
    default: return system_dark;
    }
}

Mode next_mode(Mode mode)
{
    switch (mode) {
    case Mode::System: return Mode::Light;
    case Mode::Light: return Mode::Dark;
    case Mode::Dark:
    default: return Mode::System;
    }
}

} // namespace wsltheme
