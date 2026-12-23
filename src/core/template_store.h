// WSL GUI Manager - downloaded template store (.tar, .tar.gz, .tar.xz, .wsl, .vhdx)
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace templates {

enum class TemplateKind { Tar, TarGz, TarXz, TarZst, Wsl, Vhdx, Unknown };

struct TemplateInfo {
    std::string name;        // display file name
    std::string full_path;   // absolute path
    std::string kind_name;   // "tar", "tar.gz", "tar.xz", "wsl", "vhdx"
    uint64_t size_bytes = 0;
    int64_t mtime_epoch = 0;
    bool is_reference = false; // registered by path, not copied into the store
};

TemplateKind detect_kind(const std::string& file_name);
std::string kind_name(TemplateKind kind);
std::string kind_from_name(const std::string& file_name);
bool is_supported_template(const std::string& file_name);

// Suggested distribution name deduced from a template file name.
std::string suggest_distro_name(const std::string& file_name);

// Scans the store directory (non-recursive) plus external references listed in
// <store_dir>/refs.ini. Missing directories yield an empty list.
std::vector<TemplateInfo> scan(const std::string& store_dir);
std::vector<TemplateInfo> search(const std::vector<TemplateInfo>& items, const std::string& query);

// Copies src_file into store_dir (deduplicating the file name). Returns the new path
// or an empty string on failure (with *error filled).
std::string add_copy(const std::string& store_dir, const std::string& src_file, std::string* error = nullptr);

// Registers an external file by reference (stored in refs.ini). Returns true on success.
bool add_reference(const std::string& store_dir, const std::string& external_file, std::string* error = nullptr);

// Deletes a file inside the store, or removes the reference entry for external files.
// Never deletes files outside store_dir.
bool remove(const std::string& store_dir, const std::string& full_path, std::string* error = nullptr);

std::string refs_file_path(const std::string& store_dir);
std::vector<std::string> load_references(const std::string& store_dir);

// Ensures the store directory exists. Returns true when the directory is usable.
bool ensure_dir(const std::string& store_dir);

} // namespace templates
