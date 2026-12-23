// WSL GUI Manager - .wslconfig and wsl.conf key database and INI editor
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace config {

enum class ConfigKind { WslConfig, WslConf };

enum class ValueType { Bool, Int, Size, String, Path, Enum, List };

struct KeyDef {
    ConfigKind kind;
    const char* section;
    const char* key;
    ValueType type;
    const char* default_value;
    const char* choices;   // comma separated for Enum, otherwise ""
    int min_int;           // INT_MIN sentinel means no minimum
    int max_int;           // INT_MAX sentinel means no maximum
    bool windows11_only;
    const char* desc_key;  // i18n key for the description
};

// Complete key database derived from Microsoft Learn (wsl-config).
const std::vector<KeyDef>& key_defs(ConfigKind kind);
const KeyDef* find_key_def(ConfigKind kind, const std::string& section, const std::string& key);

// Returns an empty string when the value is valid; otherwise an error code:
// "empty", "multiline", "invalid_bool", "invalid_int", "out_of_range",
// "invalid_size", "invalid_choice", "invalid_value".
std::string validate_value(ConfigKind kind, const std::string& section, const std::string& key,
                           const std::string& value);
std::string validate_doc(ConfigKind kind, const class IniDoc& doc); // first error or ""

// Normalizes a value for storage (bool/enum to lowercase, trims spaces).
std::string normalize_value(ConfigKind kind, const std::string& section, const std::string& key,
                            const std::string& value);
bool is_enum_type(const KeyDef& def);
std::vector<std::string> enum_choices(const KeyDef& def);

struct IniEntry {
    enum class Kind { Blank, Comment, Section, KeyValue, Other };
    Kind kind = Kind::Blank;
    std::string raw;      // original line for Blank/Comment/Other
    std::string section;  // Section name
    std::string key;
    std::string value;    // raw value text as written (may include quotes)
    bool modified = false;
};

class IniDoc {
public:
    static IniDoc parse(const std::string& text);
    std::string serialize() const;

    // Case-insensitive key lookup inside a section. Returns unquoted value or "".
    std::string get(const std::string& section, const std::string& key) const;
    bool has(const std::string& section, const std::string& key) const;
    void set(const std::string& section, const std::string& key, const std::string& value);
    bool remove(const std::string& section, const std::string& key);

    std::vector<std::string> sections() const;
    std::vector<std::pair<std::string, std::string>> entries(const std::string& section) const;
    const std::vector<IniEntry>& lines() const { return lines_; }
    bool empty() const { return lines_.empty(); }

    static std::string strip_quotes(const std::string& value);
    static std::string quote_if_needed(const std::string& value);

private:
    std::vector<IniEntry> lines_;
};

} // namespace config
