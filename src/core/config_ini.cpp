// WSL GUI Manager - .wslconfig and wsl.conf key database and INI editor
// Copyright (c) 2026 Hikaproj - MIT License
#include "config_ini.h"
#include "text_codec.h"
#include "wsl_commands.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>

namespace config {

namespace {
constexpr int NO_MIN = INT_MIN;
constexpr int NO_MAX = INT_MAX;

std::string desc_key_for(const char* section, const char* key)
{
    return std::string("cfg.") + section + "." + key + ".desc";
}
} // namespace

const std::vector<KeyDef>& key_defs(ConfigKind kind)
{
    static std::vector<KeyDef> wslconfig;
    static std::vector<KeyDef> wslconf;
    static std::vector<std::string> desc_storage;
    static bool init = false;
    if (!init) {
        init = true;
        const ConfigKind W = ConfigKind::WslConfig;
        const ConfigKind D = ConfigKind::WslConf;
        KeyDef defs_w[] = {
            {W, "wsl2", "kernel", ValueType::Path, "", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "kernelModules", ValueType::Path, "", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "memory", ValueType::Size, "50%", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "processors", ValueType::Int, "", "", 1, NO_MAX, false, nullptr},
            {W, "wsl2", "localhostForwarding", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "kernelCommandLine", ValueType::String, "", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "safeMode", ValueType::Bool, "false", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "swap", ValueType::Size, "25%", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "swapFile", ValueType::Path, "%Temp%\\swap.vhdx", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "guiApplications", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "debugConsole", ValueType::Bool, "false", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "maxCrashDumpCount", ValueType::Int, "10", "", 0, NO_MAX, false, nullptr},
            {W, "wsl2", "nestedVirtualization", ValueType::Bool, "true", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "vmIdleTimeout", ValueType::Int, "60000", "", 0, NO_MAX, true, nullptr},
            {W, "wsl2", "dnsProxy", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "networkingMode", ValueType::Enum, "NAT", "none,nat,bridged,mirrored,consomme", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "firewall", ValueType::Bool, "true", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "dnsTunneling", ValueType::Bool, "true", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "autoProxy", ValueType::Bool, "true", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "wsl2", "defaultVhdSize", ValueType::Size, "1099511627776", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "virtiofs", ValueType::Bool, "false", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "kernelDebugPort", ValueType::Int, "0", "", 0, 65535, false, nullptr},
            {W, "wsl2", "gpuSupport", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "systemDistro", ValueType::Path, "", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "telemetry", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "debugConsoleLogFile", ValueType::Path, "", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "kernelBootTimeout", ValueType::Int, "30000", "", 0, NO_MAX, false, nullptr},
            {W, "wsl2", "distributionStartTimeout", ValueType::Int, "60000", "", 0, NO_MAX, false, nullptr},
            {W, "wsl2", "mountDeviceTimeout", ValueType::Int, "5000", "", 0, NO_MAX, false, nullptr},
            {W, "wsl2", "crashDumpFolder", ValueType::Path, "%Temp%\\wsl-crashes", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "loadDefaultKernelModules", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "loadKernelModules", ValueType::List, "", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "wsl2", "isolateDistroCgroup", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "general", "instanceIdleTimeout", ValueType::Int, "15000", "", -1, NO_MAX, false, nullptr},
            {W, "general", "distributionInstallPath", ValueType::Path, "%LocalAppData%\\wsl", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "experimental", "autoMemoryReclaim", ValueType::Enum, "dropCache", "disabled,gradual,dropCache", NO_MIN, NO_MAX, false, nullptr},
            {W, "experimental", "sparseVhd", ValueType::Bool, "false", "", NO_MIN, NO_MAX, false, nullptr},
            {W, "experimental", "bestEffortDnsParsing", ValueType::Bool, "false", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "experimental", "dnsTunnelingIpAddress", ValueType::String, "10.255.255.254", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "experimental", "initialAutoProxyTimeout", ValueType::Int, "1000", "", 0, NO_MAX, true, nullptr},
            {W, "experimental", "ignoredPorts", ValueType::List, "", "", NO_MIN, NO_MAX, true, nullptr},
            {W, "experimental", "hostAddressLoopback", ValueType::Bool, "false", "", NO_MIN, NO_MAX, true, nullptr},
        };
        KeyDef defs_d[] = {
            {D, "automount", "enabled", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "automount", "mountFsTab", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "automount", "root", ValueType::String, "/mnt/", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "automount", "options", ValueType::String, "", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "automount", "ldconfig", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "automount", "cgroups", ValueType::Enum, "v2", "v1,v2", NO_MIN, NO_MAX, false, nullptr},
            {D, "network", "generateHosts", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "network", "generateResolvConf", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "network", "hostname", ValueType::String, "", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "interop", "enabled", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "interop", "appendWindowsPath", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "user", "default", ValueType::String, "", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "boot", "command", ValueType::String, "", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "boot", "protectBinfmt", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "boot", "systemd", ValueType::Bool, "false", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "boot", "initTimeout", ValueType::Int, "10000", "", 0, NO_MAX, false, nullptr},
            {D, "gpu", "enabled", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "gpu", "appendLibPath", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
            {D, "time", "useWindowsTimezone", ValueType::Bool, "true", "", NO_MIN, NO_MAX, false, nullptr},
        };
        // Build description key storage first so pointers stay stable.
        std::vector<KeyDef> all;
        all.insert(all.end(), defs_w, defs_w + sizeof(defs_w) / sizeof(defs_w[0]));
        all.insert(all.end(), defs_d, defs_d + sizeof(defs_d) / sizeof(defs_d[0]));
        desc_storage.clear();
        desc_storage.reserve(all.size());
        for (const KeyDef& d : all) {
            desc_storage.push_back(desc_key_for(d.section, d.key));
        }
        for (size_t i = 0; i < all.size(); ++i) {
            all[i].desc_key = desc_storage[i].c_str();
            if (all[i].kind == ConfigKind::WslConfig) {
                wslconfig.push_back(all[i]);
            } else {
                wslconf.push_back(all[i]);
            }
        }
    }
    return kind == ConfigKind::WslConfig ? wslconfig : wslconf;
}

static bool iequals(const std::string& a, const std::string& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> enum_choices(const KeyDef& def)
{
    std::vector<std::string> out;
    std::string s(def.choices ? def.choices : "");
    size_t start = 0;
    while (start <= s.size()) {
        size_t comma = s.find(',', start);
        std::string part = (comma == std::string::npos) ? s.substr(start) : s.substr(start, comma - start);
        part = text::trim(part);
        if (!part.empty()) {
            out.push_back(part);
        }
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    return out;
}

bool is_enum_type(const KeyDef& def)
{
    return def.type == ValueType::Enum;
}

const KeyDef* find_key_def(ConfigKind kind, const std::string& section, const std::string& key)
{
    for (const KeyDef& d : key_defs(kind)) {
        if (iequals(d.section, section) && iequals(d.key, key)) {
            return &d;
        }
    }
    return nullptr;
}

std::string validate_value(ConfigKind kind, const std::string& section, const std::string& key,
                           const std::string& value)
{
    if (value.find('\n') != std::string::npos || value.find('\r') != std::string::npos ||
        value.find('\0') != std::string::npos) {
        return "multiline";
    }
    std::string v = text::trim(value);
    const KeyDef* def = find_key_def(kind, section, key);
    if (!def) {
        return std::string(); // unknown keys are allowed and preserved
    }
    if (v.empty()) {
        return "empty";
    }
    switch (def->type) {
    case ValueType::Bool: {
        std::string l = text::to_lower_ascii(v);
        if (l != "true" && l != "false") return "invalid_bool";
        return std::string();
    }
    case ValueType::Int: {
        size_t i = 0;
        if (v[0] == '-' || v[0] == '+') i = 1;
        if (i >= v.size()) return "invalid_int";
        for (size_t k = i; k < v.size(); ++k) {
            if (!std::isdigit(static_cast<unsigned char>(v[k]))) return "invalid_int";
        }
        long long n = std::strtoll(v.c_str(), nullptr, 10);
        if (def->min_int != NO_MIN && n < def->min_int) return "out_of_range";
        if (def->max_int != NO_MAX && n > def->max_int) return "out_of_range";
        return std::string();
    }
    case ValueType::Size:
        if (!wsl::is_valid_size_string(v)) return "invalid_size";
        return std::string();
    case ValueType::Enum: {
        for (const std::string& c : enum_choices(*def)) {
            if (iequals(c, v)) return std::string();
        }
        return "invalid_choice";
    }
    case ValueType::String:
    case ValueType::Path:
    case ValueType::List:
        return std::string();
    }
    return "invalid_value";
}

std::string normalize_value(ConfigKind kind, const std::string& section, const std::string& key,
                            const std::string& value)
{
    std::string v = text::trim(value);
    const KeyDef* def = find_key_def(kind, section, key);
    if (!def) return v;
    if (def->type == ValueType::Bool) {
        return text::to_lower_ascii(v);
    }
    if (def->type == ValueType::Enum) {
        for (const std::string& c : enum_choices(*def)) {
            if (iequals(c, v)) return c;
        }
        return v;
    }
    return v;
}

std::string validate_doc(ConfigKind kind, const IniDoc& doc)
{
    for (const IniEntry& e : doc.lines()) {
        if (e.kind != IniEntry::Kind::KeyValue) continue;
        std::string err = validate_value(kind, e.section, e.key, IniDoc::strip_quotes(e.value));
        if (!err.empty()) {
            return e.section + "." + e.key + ":" + err;
        }
    }
    return std::string();
}

// ---------------------------------------------------------------------------
// IniDoc

std::string IniDoc::strip_quotes(const std::string& value)
{
    std::string v = text::trim(value);
    if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') || (v.front() == '\'' && v.back() == '\''))) {
        return v.substr(1, v.size() - 2);
    }
    return v;
}

std::string IniDoc::quote_if_needed(const std::string& value)
{
    if (value.find_first_of(" \t#;") != std::string::npos) {
        return "\"" + value + "\"";
    }
    return value;
}

IniDoc IniDoc::parse(const std::string& input)
{
    IniDoc doc;
    std::string s = input;
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB && static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
    std::string current_section;
    for (const std::string& raw_line : text::split_lines(s)) {
        std::string t = text::trim(raw_line);
        IniEntry e;
        if (t.empty()) {
            e.kind = IniEntry::Kind::Blank;
            e.raw = raw_line;
        } else if (t[0] == '#' || t[0] == ';') {
            e.kind = IniEntry::Kind::Comment;
            e.raw = raw_line;
        } else if (t.front() == '[') {
            size_t close = t.find(']');
            if (close != std::string::npos) {
                e.kind = IniEntry::Kind::Section;
                e.section = text::trim(t.substr(1, close - 1));
                current_section = e.section;
            } else {
                e.kind = IniEntry::Kind::Other;
                e.raw = raw_line;
            }
        } else {
            size_t eq = t.find('=');
            if (eq != std::string::npos) {
                e.kind = IniEntry::Kind::KeyValue;
                e.section = current_section;
                e.key = text::trim(t.substr(0, eq));
                e.value = text::trim(t.substr(eq + 1));
                e.raw = raw_line;
            } else {
                e.kind = IniEntry::Kind::Other;
                e.raw = raw_line;
            }
        }
        doc.lines_.push_back(e);
    }
    return doc;
}

std::string IniDoc::serialize() const
{
    std::string out;
    for (const IniEntry& e : lines_) {
        switch (e.kind) {
        case IniEntry::Kind::Blank:
        case IniEntry::Kind::Comment:
        case IniEntry::Kind::Other:
            out += e.raw;
            break;
        case IniEntry::Kind::Section:
            out += "[" + e.section + "]";
            break;
        case IniEntry::Kind::KeyValue:
            if (e.modified) {
                out += e.key + "=" + e.value;
            } else {
                out += e.raw;
            }
            break;
        }
        out += "\n";
    }
    return out;
}

std::string IniDoc::get(const std::string& section, const std::string& key) const
{
    for (const IniEntry& e : lines_) {
        if (e.kind == IniEntry::Kind::KeyValue && iequals(e.section, section) && iequals(e.key, key)) {
            return strip_quotes(e.value);
        }
    }
    return std::string();
}

bool IniDoc::has(const std::string& section, const std::string& key) const
{
    for (const IniEntry& e : lines_) {
        if (e.kind == IniEntry::Kind::KeyValue && iequals(e.section, section) && iequals(e.key, key)) {
            return true;
        }
    }
    return false;
}

void IniDoc::set(const std::string& section, const std::string& key, const std::string& value)
{
    size_t section_idx = std::string::npos;
    for (size_t i = 0; i < lines_.size(); ++i) {
        if (lines_[i].kind == IniEntry::Kind::Section && iequals(lines_[i].section, section)) {
            section_idx = i;
            break;
        }
    }
    if (section_idx == std::string::npos) {
        if (!lines_.empty()) {
            if (lines_.back().kind != IniEntry::Kind::Blank) {
                IniEntry blank;
                blank.kind = IniEntry::Kind::Blank;
                blank.raw = "";
                lines_.push_back(blank);
            }
        }
        IniEntry sec;
        sec.kind = IniEntry::Kind::Section;
        sec.section = section;
        lines_.push_back(sec);
        IniEntry kv;
        kv.kind = IniEntry::Kind::KeyValue;
        kv.section = section;
        kv.key = key;
        kv.value = value;
        kv.modified = true;
        lines_.push_back(kv);
        return;
    }
    // Existing section: update the first matching key.
    size_t end_idx = lines_.size();
    for (size_t i = section_idx + 1; i < lines_.size(); ++i) {
        if (lines_[i].kind == IniEntry::Kind::Section) {
            end_idx = i;
            break;
        }
    }
    for (size_t i = section_idx + 1; i < end_idx; ++i) {
        if (lines_[i].kind == IniEntry::Kind::KeyValue && iequals(lines_[i].key, key)) {
            lines_[i].value = value;
            lines_[i].modified = true;
            return;
        }
    }
    // Append after the last non-blank entry in this section (before trailing blanks).
    size_t insert_at = end_idx;
    while (insert_at > section_idx + 1 && lines_[insert_at - 1].kind == IniEntry::Kind::Blank) {
        --insert_at;
    }
    IniEntry kv;
    kv.kind = IniEntry::Kind::KeyValue;
    kv.section = section;
    kv.key = key;
    kv.value = value;
    kv.modified = true;
    lines_.insert(lines_.begin() + static_cast<long>(insert_at), kv);
}

bool IniDoc::remove(const std::string& section, const std::string& key)
{
    for (size_t i = 0; i < lines_.size(); ++i) {
        if (lines_[i].kind == IniEntry::Kind::KeyValue && iequals(lines_[i].section, section) &&
            iequals(lines_[i].key, key)) {
            lines_.erase(lines_.begin() + static_cast<long>(i));
            return true;
        }
    }
    return false;
}

std::vector<std::string> IniDoc::sections() const
{
    std::vector<std::string> out;
    for (const IniEntry& e : lines_) {
        if (e.kind == IniEntry::Kind::Section) {
            out.push_back(e.section);
        }
    }
    return out;
}

std::vector<std::pair<std::string, std::string>> IniDoc::entries(const std::string& section) const
{
    std::vector<std::pair<std::string, std::string>> out;
    for (const IniEntry& e : lines_) {
        if (e.kind == IniEntry::Kind::KeyValue && iequals(e.section, section)) {
            out.emplace_back(e.key, strip_quotes(e.value));
        }
    }
    return out;
}

} // namespace config
