// WSL GUI Manager - downloaded template store
// Copyright (c) 2026 Hikaproj - MIT License
#include "template_store.h"
#include "text_codec.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

namespace templates {

static std::string lower(std::string s)
{
    return text::to_lower_ascii(std::move(s));
}

static bool ends_with(const std::string& s, const std::string& suffix)
{
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

TemplateKind detect_kind(const std::string& file_name)
{
    std::string n = lower(file_name);
    // Strip trailing spaces/dots occasionally added by Windows.
    while (!n.empty() && (n.back() == ' ' || n.back() == '.')) n.pop_back();
    if (ends_with(n, ".tar.gz") || ends_with(n, ".tgz")) return TemplateKind::TarGz;
    if (ends_with(n, ".tar.xz") || ends_with(n, ".txz")) return TemplateKind::TarXz;
    if (ends_with(n, ".tar.zst") || ends_with(n, ".tzst")) return TemplateKind::TarZst;
    if (ends_with(n, ".tar")) return TemplateKind::Tar;
    if (ends_with(n, ".wsl")) return TemplateKind::Wsl;
    if (ends_with(n, ".vhdx")) return TemplateKind::Vhdx;
    return TemplateKind::Unknown;
}

std::string kind_name(TemplateKind kind)
{
    switch (kind) {
    case TemplateKind::Tar: return "tar";
    case TemplateKind::TarGz: return "tar.gz";
    case TemplateKind::TarXz: return "tar.xz";
    case TemplateKind::TarZst: return "tar.zst";
    case TemplateKind::Wsl: return "wsl";
    case TemplateKind::Vhdx: return "vhdx";
    default: return "unknown";
    }
}

std::string kind_from_name(const std::string& file_name)
{
    return kind_name(detect_kind(file_name));
}

bool is_supported_template(const std::string& file_name)
{
    return detect_kind(file_name) != TemplateKind::Unknown;
}

static std::string strip_template_suffix(const std::string& file_name)
{
    std::string n = lower(file_name);
    const char* suffixes[] = {".tar.gz", ".tar.xz", ".tar.zst", ".tgz", ".txz", ".tzst", ".tar", ".wsl", ".vhdx"};
    for (const char* suf : suffixes) {
        std::string s(suf);
        if (ends_with(n, s)) {
            return file_name.substr(0, file_name.size() - s.size());
        }
    }
    return file_name;
}

std::string suggest_distro_name(const std::string& file_name)
{
    // Use only the file name part if a full path was given.
    std::string name = file_name;
    size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos) {
        name = name.substr(slash + 1);
    }
    name = strip_template_suffix(name);
    std::string out;
    for (unsigned char c : name) {
        if (c < 0x20 || c == '"' || c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '<' ||
            c == '>' || c == '|') {
            out.push_back('_');
        } else if (c == ' ' || c == '\t') {
            out.push_back('-');
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    while (!out.empty() && out.front() == '-') out.erase(out.begin());
    if (out.empty()) {
        out = "Imported";
    }
    return out;
}

static int64_t mtime_to_epoch(fs::file_time_type ft)
{
    using namespace std::chrono;
    auto sctp = time_point_cast<system_clock::duration>(ft - fs::file_time_type::clock::now() + system_clock::now());
    return static_cast<int64_t>(duration_cast<seconds>(sctp.time_since_epoch()).count());
}

std::string refs_file_path(const std::string& store_dir)
{
    return (fs::u8path(store_dir) / "refs.ini").u8string();
}

static std::vector<std::string> read_ref_lines(const std::string& store_dir, bool* had_header, bool* trailing_nl)
{
    std::vector<std::string> out;
    std::ifstream in(fs::u8path(refs_file_path(store_dir)), std::ios::binary);
    if (!in) {
        if (had_header) *had_header = false;
        if (trailing_nl) *trailing_nl = true;
        return out;
    }
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (trailing_nl) *trailing_nl = !content.empty() && content.back() == '\n';
    if (had_header) *had_header = content.rfind("#", 0) == 0;
    for (const std::string& line : text::split_lines(content)) {
        std::string t = text::trim(line);
        if (!t.empty() && t[0] != '#') {
            out.push_back(t);
        }
    }
    return out;
}

static bool write_ref_lines(const std::string& store_dir, const std::vector<std::string>& lines, std::string* error)
{
    std::error_code ec;
    fs::create_directories(fs::u8path(store_dir), ec);
    if (ec) {
        if (error) *error = "create_dir_failed";
        return false;
    }
    std::ofstream out(fs::u8path(refs_file_path(store_dir)), std::ios::binary | std::ios::trunc);
    if (!out) {
        if (error) *error = "write_failed";
        return false;
    }
    out << "# WSL GUI Manager template references\n";
    for (const std::string& l : lines) {
        out << l << "\n";
    }
    out.flush();
    if (!out.good()) {
        if (error) *error = "write_failed";
        return false;
    }
    return true;
}

std::vector<std::string> load_references(const std::string& store_dir)
{
    return read_ref_lines(store_dir, nullptr, nullptr);
}

static bool make_info(const fs::path& p, bool is_ref, TemplateInfo* info)
{
    std::error_code ec;
    if (!fs::is_regular_file(p, ec) || ec) {
        return false;
    }
    auto sz = fs::file_size(p, ec);
    if (ec) return false;
    auto ft = fs::last_write_time(p, ec);
    info->full_path = p.u8string();
    info->name = p.filename().u8string();
    info->kind_name = kind_from_name(info->name);
    info->size_bytes = static_cast<uint64_t>(sz);
    info->mtime_epoch = ec ? 0 : mtime_to_epoch(ft);
    info->is_reference = is_ref;
    return true;
}

std::vector<TemplateInfo> scan(const std::string& store_dir)
{
    std::vector<TemplateInfo> out;
    std::error_code ec;
    fs::path dir = fs::u8path(store_dir);
    if (!store_dir.empty() && fs::is_directory(dir, ec)) {
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (ec) break;
            if (!entry.is_regular_file(ec)) continue;
            fs::path p = entry.path();
            std::string name = p.filename().u8string();
            if (!is_supported_template(name)) continue;
            TemplateInfo info;
            if (make_info(p, false, &info)) {
                out.push_back(info);
            }
        }
    }
    std::vector<std::string> refs = load_references(store_dir);
    for (const std::string& r : refs) {
        fs::path p = fs::u8path(r);
        std::string name = p.filename().u8string();
        if (!is_supported_template(name)) continue;
        TemplateInfo info;
        if (make_info(p, true, &info)) {
            bool dup = false;
            for (const TemplateInfo& existing : out) {
                if (existing.full_path == info.full_path) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                out.push_back(info);
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const TemplateInfo& a, const TemplateInfo& b) {
        return lower(a.name) < lower(b.name);
    });
    return out;
}

std::vector<TemplateInfo> search(const std::vector<TemplateInfo>& items, const std::string& query)
{
    std::string q = lower(text::trim(query));
    if (q.empty()) {
        return items;
    }
    std::vector<TemplateInfo> out;
    for (const TemplateInfo& t : items) {
        if (lower(t.name).find(q) != std::string::npos || lower(t.kind_name).find(q) != std::string::npos) {
            out.push_back(t);
        }
    }
    return out;
}

bool ensure_dir(const std::string& store_dir)
{
    if (store_dir.empty()) return false;
    std::error_code ec;
    fs::create_directories(fs::u8path(store_dir), ec);
    if (ec) {
        return fs::is_directory(fs::u8path(store_dir), ec);
    }
    return true;
}

static fs::path dedupe_destination(const fs::path& dir, const std::string& file_name)
{
    fs::path candidate = dir / fs::u8path(file_name);
    std::error_code ec;
    if (!fs::exists(candidate, ec)) {
        return candidate;
    }
    std::string lname = lower(file_name);
    std::string base = file_name;
    std::string suffix;
    auto ends_ci = [&lname](const std::string& suf) {
        return lname.size() >= suf.size() && lname.compare(lname.size() - suf.size(), suf.size(), suf) == 0;
    };
    if (ends_ci(".tar.gz")) {
        suffix = file_name.substr(file_name.size() - 7);
    } else if (ends_ci(".tar.xz")) {
        suffix = file_name.substr(file_name.size() - 7);
    } else if (ends_ci(".tar.zst")) {
        suffix = file_name.substr(file_name.size() - 8);
    } else if (ends_ci(".tgz")) {
        suffix = file_name.substr(file_name.size() - 4);
    } else if (ends_ci(".txz")) {
        suffix = file_name.substr(file_name.size() - 4);
    } else if (ends_ci(".tzst")) {
        suffix = file_name.substr(file_name.size() - 5);
    } else if (ends_ci(".tar")) {
        suffix = file_name.substr(file_name.size() - 4);
    } else if (ends_ci(".wsl")) {
        suffix = file_name.substr(file_name.size() - 4);
    } else if (ends_ci(".vhdx")) {
        suffix = file_name.substr(file_name.size() - 5);
    }
    if (!suffix.empty() && base.size() > suffix.size()) {
        base = base.substr(0, base.size() - suffix.size());
    }
    for (int i = 2; i < 10000; ++i) {
        std::string name = base + " (" + std::to_string(i) + ")" + suffix;
        candidate = dir / fs::u8path(name);
        if (!fs::exists(candidate, ec)) {
            return candidate;
        }
    }
    return dir / fs::u8path(file_name);
}

std::string add_copy(const std::string& store_dir, const std::string& src_file, std::string* error)
{
    fs::path src = fs::u8path(src_file);
    std::error_code ec;
    if (!fs::is_regular_file(src, ec) || ec) {
        if (error) *error = "source_missing";
        return std::string();
    }
    std::string name = src.filename().u8string();
    if (!is_supported_template(name)) {
        if (error) *error = "unsupported_type";
        return std::string();
    }
    if (!ensure_dir(store_dir)) {
        if (error) *error = "create_dir_failed";
        return std::string();
    }
    fs::path dest = dedupe_destination(fs::u8path(store_dir), name);
    fs::copy_file(src, dest, fs::copy_options::none, ec);
    if (ec) {
        if (error) *error = "copy_failed";
        return std::string();
    }
    return dest.u8string();
}

bool add_reference(const std::string& store_dir, const std::string& external_file, std::string* error)
{
    fs::path src = fs::u8path(external_file);
    std::error_code ec;
    if (!fs::is_regular_file(src, ec) || ec) {
        if (error) *error = "source_missing";
        return false;
    }
    std::string norm = fs::weakly_canonical(src, ec).u8string();
    if (ec) norm = src.lexically_normal().u8string();
    if (!is_supported_template(norm)) {
        if (error) *error = "unsupported_type";
        return false;
    }
    std::vector<std::string> refs = load_references(store_dir);
    for (const std::string& r : refs) {
        if (fs::weakly_canonical(fs::u8path(r), ec).u8string() == norm) {
            return true; // already registered
        }
    }
    refs.push_back(norm);
    return write_ref_lines(store_dir, refs, error);
}

bool remove(const std::string& store_dir, const std::string& full_path, std::string* error)
{
    std::vector<std::string> refs = load_references(store_dir);
    std::error_code cmp_ec;
    fs::path target_cmp = fs::weakly_canonical(fs::u8path(full_path), cmp_ec);
    if (cmp_ec) target_cmp = fs::u8path(full_path).lexically_normal();
    for (size_t i = 0; i < refs.size(); ++i) {
        bool match = (refs[i] == full_path);
        if (!match) {
            std::error_code ref_ec;
            fs::path ref_cmp = fs::weakly_canonical(fs::u8path(refs[i]), ref_ec);
            if (ref_ec) ref_cmp = fs::u8path(refs[i]).lexically_normal();
            match = (ref_cmp == target_cmp);
        }
        if (match) {
            refs.erase(refs.begin() + static_cast<long>(i));
            return write_ref_lines(store_dir, refs, error);
        }
    }
    std::error_code ec;
    fs::path store = fs::weakly_canonical(fs::u8path(store_dir), ec);
    if (ec) {
        if (error) *error = "store_missing";
        return false;
    }
    std::error_code ec2;
    fs::path target = fs::weakly_canonical(fs::u8path(full_path), ec2);
    if (ec2) {
        if (error) *error = "not_found";
        return false;
    }
    std::string s_store = store.generic_u8string();
    std::string s_target = target.generic_u8string();
    if (s_target.size() <= s_store.size() || s_target.compare(0, s_store.size(), s_store) != 0 ||
        (s_target.size() > s_store.size() && s_target[s_store.size()] != '/')) {
        if (error) *error = "outside_store";
        return false;
    }
    if (!fs::exists(target, ec2) || !fs::is_regular_file(target, ec2)) {
        if (error) *error = "not_found";
        return false;
    }
    fs::remove(target, ec2);
    if (ec2) {
        if (error) *error = "delete_failed";
        return false;
    }
    return true;
}

} // namespace templates
