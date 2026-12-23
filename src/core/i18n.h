// WSL GUI Manager - internationalization (8 languages)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>
#include <vector>

namespace i18n {

enum class Lang { Ja = 0, En, ZhCN, ZhTW, Ko, Es, Fr, De };

struct LangInfo {
    Lang lang;
    const char* code;
    const char* native_name;
};

const std::vector<LangInfo>& languages();

Lang from_code(const std::string& code, Lang fallback = Lang::Ja);
const char* code(Lang lang);
const char* native_name(Lang lang);

// Returns the translated text, or the key itself when missing.
const char* tr(Lang lang, const char* key);
// Returns nullptr when the key does not exist in the table (language cells may be empty only on error).
const char* raw(Lang lang, const char* key);
bool has_key(const char* key);

const std::vector<const char*>& all_keys();

// Replaces {0}, {1}, ... in the translated text.
std::string trf(Lang lang, const char* key, const std::vector<std::string>& args);

// Maps a Windows LANGID to one of the supported languages (unknown -> English).
Lang detect_from_langid(unsigned langid);

} // namespace i18n
