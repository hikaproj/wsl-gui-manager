// WSL GUI Manager - appearance theme helpers (pure logic, unit tested)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>

namespace wsltheme {

enum class Mode { System = 0, Light, Dark };

// Accepts "system", "light", "dark" (case-insensitive). Unknown values fall back.
Mode parse_mode(const std::string& value, Mode fallback = Mode::System);
const char* mode_code(Mode mode);
// i18n key for the mode label ("theme.system" / "theme.light" / "theme.dark").
const char* mode_key(Mode mode);
std::string normalize_mode(const std::string& value);

// Resolves the effective appearance: System follows the Windows light/dark setting.
bool resolve_dark(Mode mode, bool system_dark);
// Cycles System -> Light -> Dark -> System (used by the sidebar theme button).
Mode next_mode(Mode mode);

} // namespace wsltheme
