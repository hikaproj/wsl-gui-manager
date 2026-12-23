// WSL GUI Manager - wsl.exe command builders
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>
#include <vector>

namespace wsl {

// A wsl.exe invocation. args excludes the executable name (wsl.exe).
struct Command {
    std::vector<std::string> args;
    std::string to_string(const std::string& exe = "wsl.exe") const;
    bool empty() const { return args.empty(); }
};

// Quote one argument following the Microsoft C runtime argv rules.
std::string quote_arg(const std::string& arg);

// Join an executable and arguments into a Windows command line.
std::string join_command_line(const std::string& exe, const std::vector<std::string>& args);

struct ListOptions {
    bool verbose = false;
    bool running = false;
    bool all = false;
    bool quiet = false;
    bool online = false;
};

struct InstallOptions {
    std::string distribution;   // --distribution
    std::string name;           // --name (newer WSL)
    std::string location;       // --location
    std::string from_file;      // --from-file (newer WSL)
    std::string vhd_size;       // --vhd-size (newer WSL)
    int version = 0;            // --version 1|2 (0 = not specified)
    bool web_download = false;  // --web-download
    bool no_launch = false;     // --no-launch
    bool no_distribution = false; // --no-distribution
    bool enable_wsl1 = false;   // --enable-wsl1
    bool inbox = false;         // --inbox
    bool fixed_vhd = false;     // --fixed-vhd (newer WSL)
    bool legacy = false;        // use --install with no options (bare)
};

struct ImportOptions {
    std::string distribution;
    std::string install_location;
    std::string file_name;
    int version = 0;            // --version 1|2
    bool vhd = false;           // --vhd
};

struct ExportOptions {
    std::string distribution;
    std::string file_name;
    bool vhd = false;
};

struct MountOptions {
    std::string disk_path;      // e.g. \\.\PHYSICALDRIVE1 or path to .vhdx
    bool vhd = false;           // --vhd
    bool bare = false;          // --bare
    std::string type;           // --type ext4
    std::string options;        // --options data=ordered
    std::string partition;      // --partition 1
    std::string name;           // --name myDisk
};

struct UpdateOptions {
    bool pre_release = false;   // --pre-release
    bool web_download = false;  // --web-download
};

struct RunOptions {
    std::string distribution;   // --distribution
    std::string distribution_id; // --distribution-id
    std::string user;           // --user
    std::string cd;             // --cd
    std::string shell_type;     // --shell-type standard|login|nologin|none
    bool system = false;        // --system
    bool exec = false;          // --exec / -e
    std::vector<std::string> command; // command and its arguments
};

// Basic management commands
Command list(const ListOptions& opt);
Command install(const InstallOptions& opt);
Command set_default(const std::string& distro);
Command set_default_version(int version);
Command set_version(const std::string& distro, int version);
Command terminate(const std::string& distro);
Command shutdown();
Command status();
Command version();
Command update(const UpdateOptions& opt);
Command help();
Command debug_shell();

// Export / import / unregister
Command export_distro(const ExportOptions& opt);
Command import_distro(const ImportOptions& opt);
Command import_in_place(const std::string& distro, const std::string& vhdx_file);
Command unregister(const std::string& distro);

// --manage family
Command manage_move(const std::string& distro, const std::string& location);
Command manage_set_sparse(const std::string& distro, bool sparse);
Command manage_set_default_user(const std::string& distro, const std::string& user);
Command manage_resize(const std::string& distro, const std::string& size);

// Disk mounting
Command mount_disk(const MountOptions& opt);
Command unmount(const std::string& disk_path = std::string());

// Running commands inside a distribution / system distro
Command run(const RunOptions& opt);
Command system_shell(const std::string& distro = std::string());
Command hostname_ip(const std::string& distro = std::string());

// Helpers
std::string trim_copy(const std::string& s);
bool is_valid_distro_name(const std::string& name);
bool is_valid_size_string(const std::string& s);
bool is_valid_shell_type(const std::string& s);
bool is_valid_network_mode(const std::string& s);

} // namespace wsl
