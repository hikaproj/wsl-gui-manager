// WSL GUI Manager - wsl.exe command builders
// Copyright (c) 2026 Hikaproj - MIT License
#include "wsl_commands.h"

#include <algorithm>
#include <cctype>
#include <cstdint>

namespace wsl {

std::string trim_copy(const std::string& s)
{
    size_t a = 0;
    size_t b = s.size();
    while (a < b && static_cast<unsigned char>(s[a]) <= ' ') ++a;
    while (b > a && static_cast<unsigned char>(s[b - 1]) <= ' ') --b;
    return s.substr(a, b - a);
}

std::string quote_arg(const std::string& arg)
{
    if (arg.empty()) {
        return "\"\"";
    }
    bool need_quotes = false;
    for (char c : arg) {
        if (c == ' ' || c == '\t' || c == '"' || c == '\n' || c == '\r' || c == '\v') {
            need_quotes = true;
            break;
        }
    }
    if (!need_quotes) {
        return arg;
    }
    std::string out;
    out.reserve(arg.size() + 8);
    out.push_back('"');
    size_t backslashes = 0;
    for (char c : arg) {
        if (c == '\\') {
            ++backslashes;
        } else if (c == '"') {
            out.append(backslashes * 2 + 1, '\\');
            out.push_back('"');
            backslashes = 0;
        } else {
            out.append(backslashes, '\\');
            backslashes = 0;
            out.push_back(c);
        }
    }
    out.append(backslashes * 2, '\\');
    out.push_back('"');
    return out;
}

std::string join_command_line(const std::string& exe, const std::vector<std::string>& args)
{
    std::string out;
    bool exe_has_space = exe.find_first_of(" \t") != std::string::npos;
    if (exe_has_space) {
        out = "\"" + exe + "\"";
    } else {
        out = exe;
    }
    for (const std::string& a : args) {
        out.push_back(' ');
        out += quote_arg(a);
    }
    return out;
}

std::string Command::to_string(const std::string& exe) const
{
    return join_command_line(exe, args);
}

static Command make(std::initializer_list<const char*> args)
{
    Command c;
    c.args.assign(args.begin(), args.end());
    return c;
}

Command list(const ListOptions& opt)
{
    Command c;
    c.args.push_back("--list");
    if (opt.online) {
        c.args.push_back("--online");
        return c;
    }
    if (opt.verbose) {
        c.args.push_back("--verbose");
    }
    if (opt.running) {
        c.args.push_back("--running");
    }
    if (opt.all) {
        c.args.push_back("--all");
    }
    if (opt.quiet) {
        c.args.push_back("--quiet");
    }
    return c;
}

Command install(const InstallOptions& opt)
{
    Command c;
    c.args.push_back("--install");
    if (opt.legacy) {
        return c;
    }
    if (!opt.distribution.empty()) {
        c.args.push_back("--distribution");
        c.args.push_back(opt.distribution);
    }
    if (!opt.name.empty()) {
        c.args.push_back("--name");
        c.args.push_back(opt.name);
    }
    if (!opt.location.empty()) {
        c.args.push_back("--location");
        c.args.push_back(opt.location);
    }
    if (!opt.from_file.empty()) {
        c.args.push_back("--from-file");
        c.args.push_back(opt.from_file);
    }
    if (opt.version == 1 || opt.version == 2) {
        c.args.push_back("--version");
        c.args.push_back(std::to_string(opt.version));
    }
    if (!opt.vhd_size.empty()) {
        c.args.push_back("--vhd-size");
        c.args.push_back(opt.vhd_size);
    }
    if (opt.fixed_vhd) {
        c.args.push_back("--fixed-vhd");
    }
    if (opt.web_download) {
        c.args.push_back("--web-download");
    }
    if (opt.no_launch) {
        c.args.push_back("--no-launch");
    }
    if (opt.no_distribution) {
        c.args.push_back("--no-distribution");
    }
    if (opt.enable_wsl1) {
        c.args.push_back("--enable-wsl1");
    }
    if (opt.inbox) {
        c.args.push_back("--inbox");
    }
    return c;
}

Command set_default(const std::string& distro)
{
    return make({"--set-default", distro.c_str()});
}

Command set_default_version(int version)
{
    Command c;
    c.args = {"--set-default-version", version == 1 ? "1" : "2"};
    return c;
}

Command set_version(const std::string& distro, int version)
{
    Command c;
    c.args = {"--set-version", distro, version == 1 ? "1" : "2"};
    return c;
}

Command terminate(const std::string& distro)
{
    return make({"--terminate", distro.c_str()});
}

Command shutdown()
{
    return make({"--shutdown"});
}

Command status()
{
    return make({"--status"});
}

Command version()
{
    return make({"--version"});
}

Command update(const UpdateOptions& opt)
{
    Command c;
    c.args.push_back("--update");
    if (opt.pre_release) {
        c.args.push_back("--pre-release");
    }
    if (opt.web_download) {
        c.args.push_back("--web-download");
    }
    return c;
}

Command help()
{
    return make({"--help"});
}

Command debug_shell()
{
    return make({"--debug-shell"});
}

Command export_distro(const ExportOptions& opt)
{
    Command c;
    c.args.push_back("--export");
    c.args.push_back(opt.distribution);
    c.args.push_back(opt.file_name);
    if (opt.vhd) {
        c.args.push_back("--vhd");
    }
    return c;
}

Command import_distro(const ImportOptions& opt)
{
    Command c;
    c.args.push_back("--import");
    c.args.push_back(opt.distribution);
    c.args.push_back(opt.install_location);
    c.args.push_back(opt.file_name);
    if (opt.vhd) {
        c.args.push_back("--vhd");
    }
    if (opt.version == 1 || opt.version == 2) {
        c.args.push_back("--version");
        c.args.push_back(std::to_string(opt.version));
    }
    return c;
}

Command import_in_place(const std::string& distro, const std::string& vhdx_file)
{
    Command c;
    c.args.push_back("--import-in-place");
    c.args.push_back(distro);
    c.args.push_back(vhdx_file);
    return c;
}

Command unregister(const std::string& distro)
{
    return make({"--unregister", distro.c_str()});
}

Command manage_move(const std::string& distro, const std::string& location)
{
    Command c;
    c.args = {"--manage", distro, "--move", location};
    return c;
}

Command manage_set_sparse(const std::string& distro, bool sparse)
{
    Command c;
    c.args = {"--manage", distro, "--set-sparse", sparse ? "true" : "false"};
    return c;
}

Command manage_set_default_user(const std::string& distro, const std::string& user)
{
    Command c;
    c.args = {"--manage", distro, "--set-default-user", user};
    return c;
}

Command manage_resize(const std::string& distro, const std::string& size)
{
    Command c;
    c.args = {"--manage", distro, "--resize", size};
    return c;
}

Command mount_disk(const MountOptions& opt)
{
    Command c;
    c.args.push_back("--mount");
    c.args.push_back(opt.disk_path);
    if (opt.vhd) {
        c.args.push_back("--vhd");
    }
    if (opt.bare) {
        c.args.push_back("--bare");
    }
    if (!opt.type.empty()) {
        c.args.push_back("--type");
        c.args.push_back(opt.type);
    }
    if (!opt.options.empty()) {
        c.args.push_back("--options");
        c.args.push_back(opt.options);
    }
    if (!opt.partition.empty()) {
        c.args.push_back("--partition");
        c.args.push_back(opt.partition);
    }
    if (!opt.name.empty()) {
        c.args.push_back("--name");
        c.args.push_back(opt.name);
    }
    return c;
}

Command unmount(const std::string& disk_path)
{
    if (disk_path.empty()) {
        return make({"--unmount"});
    }
    return make({"--unmount", disk_path.c_str()});
}

Command run(const RunOptions& opt)
{
    Command c;
    if (!opt.distribution.empty()) {
        c.args.push_back("--distribution");
        c.args.push_back(opt.distribution);
    }
    if (!opt.distribution_id.empty()) {
        c.args.push_back("--distribution-id");
        c.args.push_back(opt.distribution_id);
    }
    if (!opt.user.empty()) {
        c.args.push_back("--user");
        c.args.push_back(opt.user);
    }
    if (opt.system) {
        c.args.push_back("--system");
    }
    if (!opt.cd.empty()) {
        c.args.push_back("--cd");
        c.args.push_back(opt.cd);
    }
    if (!opt.shell_type.empty()) {
        c.args.push_back("--shell-type");
        c.args.push_back(opt.shell_type);
    }
    if (opt.exec) {
        c.args.push_back("--exec");
    }
    for (const std::string& a : opt.command) {
        c.args.push_back(a);
    }
    return c;
}

Command system_shell(const std::string& distro)
{
    Command c;
    c.args.push_back("--system");
    if (!distro.empty()) {
        c.args.push_back("--distribution");
        c.args.push_back(distro);
    }
    return c;
}

Command hostname_ip(const std::string& distro)
{
    Command c;
    if (!distro.empty()) {
        c.args.push_back("--distribution");
        c.args.push_back(distro);
    }
    c.args.push_back("hostname");
    c.args.push_back("-I");
    return c;
}

bool is_valid_distro_name(const std::string& name)
{
    std::string t = trim_copy(name);
    if (t.empty() || t.size() > 256) {
        return false;
    }
    if (t[0] == '-') {
        return false;
    }
    for (unsigned char c : t) {
        if (c < 0x20 || c == 0x7F || c == '"' || c == '/' || c == '\\') {
            return false;
        }
    }
    return true;
}

bool is_valid_size_string(const std::string& s)
{
    std::string t = trim_copy(s);
    if (t.empty()) {
        return false;
    }
    size_t i = 0;
    bool has_digit = false;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) {
        has_digit = true;
        ++i;
    }
    if (!has_digit) {
        return false;
    }
    std::string unit = t.substr(i);
    for (char& ch : unit) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    if (unit.empty() || unit == "B" || unit == "K" || unit == "KB" || unit == "M" || unit == "MB" ||
        unit == "G" || unit == "GB" || unit == "T" || unit == "TB") {
        return true;
    }
    return false;
}

bool is_valid_shell_type(const std::string& s)
{
    std::string t = trim_copy(s);
    return t == "standard" || t == "login" || t == "nologin" || t == "none";
}

bool is_valid_network_mode(const std::string& s)
{
    std::string t = trim_copy(s);
    for (char& ch : t) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return t == "none" || t == "nat" || t == "bridged" || t == "mirrored" || t == "consomme" || t == "virtioproxy";
}

} // namespace wsl
