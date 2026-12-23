// WSL GUI Manager - text codec and string utilities (portable, no OS headers)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace text {

// Encode/decode UTF-16LE <-> UTF-8. Surrogate pairs are handled; invalid
// sequences become U+FFFD. No BOM is added.
std::string utf16le_to_utf8(const std::u16string& s);
std::u16string utf8_to_utf16le(const std::string& s);

// Decode raw bytes produced by wsl.exe (which may be UTF-16LE with or without
// BOM, UTF-8 with BOM, or plain UTF-8, often with stray NUL bytes).
std::string decode_console(const std::string& bytes);

bool looks_like_utf16le(const std::string& bytes);

// Remove all NUL bytes.
std::string strip_nuls(const std::string& s);

// Whitespace trimming (ASCII whitespace).
std::string trim(const std::string& s);
std::string trim_right(const std::string& s);

// ASCII lowercase (leaves non-ASCII bytes untouched).
std::string to_lower_ascii(std::string s);

// Split into lines, accepting \r\n, \n and \r. Trailing empty line is dropped.
std::vector<std::string> split_lines(const std::string& s);

// Human readable byte count such as "1.5 GB".
std::string format_bytes(uint64_t bytes);

// Count UTF-8 code points (used by UI width calculations).
size_t utf8_length(const std::string& s);

} // namespace text
