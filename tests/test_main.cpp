// WSL GUI Manager - unit tests (portable core, runs on Linux and Windows)
// Copyright (c) 2026 Hikaproj - MIT License
#include "../src/core/app_settings.h"
#include "../src/core/config_ini.h"
#include "../src/core/i18n.h"
#include "../src/core/template_store.h"
#include "../src/core/text_codec.h"
#include "../src/core/tray_model.h"
#include "../src/core/theme.h"
#include "../src/core/ui_layout.h"
#include "../src/core/wsl_commands.h"
#include "../src/core/wsl_parser.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static int g_checks = 0;
static int g_failures = 0;
static std::string g_current;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        ++g_checks;                                                                                \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::cout << "FAIL [" << g_current << "] " << __FILE__ << ":" << __LINE__ << ": "     \
                      << #cond << "\n";                                                            \
        }                                                                                          \
    } while (0)

#define CHECK_EQ(a, b)                                                                             \
    do {                                                                                           \
        ++g_checks;                                                                                \
        auto va = (a);                                                                             \
        auto vb = (b);                                                                             \
        if (!(va == vb)) {                                                                         \
            ++g_failures;                                                                          \
            std::cout << "FAIL [" << g_current << "] " << __FILE__ << ":" << __LINE__ << ": "     \
                      << #a << " == " << #b << "\n  left:  " << va << "\n  right: " << vb << "\n"; \
        }                                                                                          \
    } while (0)

static void section(const char* name)
{
    g_current = name;
    std::cout << "== " << name << "\n";
}

static fs::path make_temp_dir(const std::string& tag)
{
    fs::path base = fs::temp_directory_path() / ("wslgm_test_" + tag + "_" + std::to_string(std::rand()));
    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(base, ec);
    return base;
}

static void write_text_file(const fs::path& p, const std::string& content)
{
    std::ofstream out(p, std::ios::binary);
    out << content;
}

static std::string utf16le_bytes(const std::u16string& s, bool bom)
{
    std::string out;
    if (bom) {
        out.push_back(static_cast<char>(0xFF));
        out.push_back(static_cast<char>(0xFE));
    }
    for (char16_t c : s) {
        out.push_back(static_cast<char>(c & 0xFF));
        out.push_back(static_cast<char>((c >> 8) & 0xFF));
    }
    return out;
}

// ---------------------------------------------------------------------------
static void test_text_codec()
{
    section("text_codec");
    std::u16string u = u"Hello \u65e5\u672c\u8a9e \U0001F600!";
    std::string utf8 = text::utf16le_to_utf8(u);
    std::u16string back = text::utf8_to_utf16le(utf8);
    CHECK(back == u);

    // UTF-16LE bytes with BOM
    std::string bytes = utf16le_bytes(u"Ubuntu \u5b9f\u884c\u4e2d 2", true);
    std::string decoded = text::decode_console(bytes);
    CHECK_EQ(decoded, std::string("Ubuntu \xe5\xae\x9f\xe8\xa1\x8c\xe4\xb8\xad 2"));

    // UTF-16LE without BOM
    std::string no_bom = utf16le_bytes(u"NAME STATE VERSION", false);
    CHECK(text::looks_like_utf16le(no_bom));
    CHECK_EQ(text::decode_console(no_bom), std::string("NAME STATE VERSION"));

    // Plain UTF-8 with stray NUL bytes
    std::string with_nuls = std::string("A\0B\0C", 5);
    CHECK_EQ(text::decode_console(with_nuls), std::string("ABC"));

    std::vector<std::string> lines = text::split_lines("a\r\nb\nc\rd");
    CHECK_EQ(std::to_string(lines.size()), std::string("4"));
    CHECK_EQ(lines[3], std::string("d"));
    CHECK_EQ(text::trim("  hi \t\n"), std::string("hi"));
    CHECK_EQ(text::to_lower_ascii("AbC"), std::string("abc"));
    CHECK_EQ(text::format_bytes(0), std::string("0 B"));
    CHECK_EQ(text::format_bytes(1536), std::string("1.50 KB"));
    CHECK_EQ(text::utf8_length("\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e"), static_cast<size_t>(3));
}

// ---------------------------------------------------------------------------
static void test_wsl_commands()
{
    section("wsl_commands.quote");
    CHECK_EQ(wsl::quote_arg("Ubuntu"), std::string("Ubuntu"));
    CHECK_EQ(wsl::quote_arg(""), std::string("\"\""));
    CHECK_EQ(wsl::quote_arg("My Distro"), std::string("\"My Distro\""));
    CHECK_EQ(wsl::quote_arg("C:\\Users\\name\\file.tar"), std::string("C:\\Users\\name\\file.tar"));
    CHECK_EQ(wsl::quote_arg("C:\\My Dir\\file.tar"), std::string("\"C:\\My Dir\\file.tar\""));
    CHECK_EQ(wsl::quote_arg("say \"hi\""), std::string("\"say \\\"hi\\\"\""));
    CHECK_EQ(wsl::quote_arg("C:\\dir with space\\"), std::string("\"C:\\dir with space\\\\\""));
    CHECK_EQ(wsl::quote_arg("a\\\\b"), std::string("a\\\\b"));

    section("wsl_commands.list");
    {
        wsl::ListOptions o;
        o.verbose = true;
        CHECK_EQ(wsl::list(o).to_string(), std::string("wsl.exe --list --verbose"));
        o.running = true;
        o.all = true;
        CHECK_EQ(wsl::list(o).to_string(), std::string("wsl.exe --list --verbose --running --all"));
        wsl::ListOptions q;
        q.quiet = true;
        CHECK_EQ(wsl::list(q).to_string(), std::string("wsl.exe --list --quiet"));
        wsl::ListOptions online;
        online.online = true;
        CHECK_EQ(wsl::list(online).to_string(), std::string("wsl.exe --list --online"));
    }

    section("wsl_commands.install");
    {
        wsl::InstallOptions o;
        CHECK_EQ(wsl::install(o).to_string(), std::string("wsl.exe --install"));
        o.legacy = true;
        o.distribution = "Ubuntu";
        CHECK_EQ(wsl::install(o).to_string(), std::string("wsl.exe --install"));

        wsl::InstallOptions full;
        full.distribution = "Ubuntu-24.04";
        full.name = "My Ubuntu";
        full.location = "D:\\WSL\\My Ubuntu";
        full.from_file = "C:\\tmp\\ubuntu.wsl";
        full.version = 2;
        full.vhd_size = "64GB";
        full.fixed_vhd = true;
        full.web_download = true;
        full.no_launch = true;
        full.no_distribution = true;
        full.enable_wsl1 = true;
        full.inbox = true;
        std::string s = wsl::install(full).to_string();
        CHECK_EQ(s, std::string("wsl.exe --install --distribution Ubuntu-24.04 --name \"My Ubuntu\" "
                                "--location \"D:\\WSL\\My Ubuntu\" --from-file C:\\tmp\\ubuntu.wsl "
                                "--version 2 --vhd-size 64GB --fixed-vhd --web-download --no-launch "
                                "--no-distribution --enable-wsl1 --inbox"));
    }

    section("wsl_commands.manage");
    {
        CHECK_EQ(wsl::set_default("Ubuntu").to_string(), std::string("wsl.exe --set-default Ubuntu"));
        CHECK_EQ(wsl::set_default("My Distro").to_string(), std::string("wsl.exe --set-default \"My Distro\""));
        CHECK_EQ(wsl::set_default_version(2).to_string(), std::string("wsl.exe --set-default-version 2"));
        CHECK_EQ(wsl::set_default_version(1).to_string(), std::string("wsl.exe --set-default-version 1"));
        CHECK_EQ(wsl::set_version("Ubuntu", 2).to_string(), std::string("wsl.exe --set-version Ubuntu 2"));
        CHECK_EQ(wsl::terminate("Ubuntu").to_string(), std::string("wsl.exe --terminate Ubuntu"));
        CHECK_EQ(wsl::shutdown().to_string(), std::string("wsl.exe --shutdown"));
        CHECK_EQ(wsl::status().to_string(), std::string("wsl.exe --status"));
        CHECK_EQ(wsl::version().to_string(), std::string("wsl.exe --version"));
        CHECK_EQ(wsl::help().to_string(), std::string("wsl.exe --help"));
        CHECK_EQ(wsl::debug_shell().to_string(), std::string("wsl.exe --debug-shell"));
        CHECK_EQ(wsl::unregister("Debian").to_string(), std::string("wsl.exe --unregister Debian"));
    }

    section("wsl_commands.update");
    {
        wsl::UpdateOptions u;
        CHECK_EQ(wsl::update(u).to_string(), std::string("wsl.exe --update"));
        u.pre_release = true;
        CHECK_EQ(wsl::update(u).to_string(), std::string("wsl.exe --update --pre-release"));
        u.web_download = true;
        CHECK_EQ(wsl::update(u).to_string(), std::string("wsl.exe --update --pre-release --web-download"));
    }

    section("wsl_commands.export_import");
    {
        wsl::ExportOptions e;
        e.distribution = "Ubuntu";
        e.file_name = "C:\\Backup\\ubuntu.tar";
        CHECK_EQ(wsl::export_distro(e).to_string(), std::string("wsl.exe --export Ubuntu C:\\Backup\\ubuntu.tar"));
        e.vhd = true;
        CHECK_EQ(wsl::export_distro(e).to_string(), std::string("wsl.exe --export Ubuntu C:\\Backup\\ubuntu.tar --vhd"));

        wsl::ImportOptions im;
        im.distribution = "Ubuntu";
        im.install_location = "D:\\WSL\\Ubuntu";
        im.file_name = "D:\\Templates\\ubuntu.tar.gz";
        CHECK_EQ(wsl::import_distro(im).to_string(),
                 std::string("wsl.exe --import Ubuntu D:\\WSL\\Ubuntu D:\\Templates\\ubuntu.tar.gz"));
        im.vhd = true;
        im.version = 2;
        CHECK_EQ(wsl::import_distro(im).to_string(),
                 std::string("wsl.exe --import Ubuntu D:\\WSL\\Ubuntu D:\\Templates\\ubuntu.tar.gz --vhd --version 2"));

        CHECK_EQ(wsl::import_in_place("Dev", "C:\\Disks\\dev.vhdx").to_string(),
                 std::string("wsl.exe --import-in-place Dev C:\\Disks\\dev.vhdx"));
    }

    section("wsl_commands.manage_family");
    {
        CHECK_EQ(wsl::manage_move("Ubuntu", "E:\\WSL\\Ubuntu").to_string(),
                 std::string("wsl.exe --manage Ubuntu --move E:\\WSL\\Ubuntu"));
        CHECK_EQ(wsl::manage_move("Ubuntu", "E:\\My WSL\\Ubuntu").to_string(),
                 std::string("wsl.exe --manage Ubuntu --move \"E:\\My WSL\\Ubuntu\""));
        CHECK_EQ(wsl::manage_set_sparse("Ubuntu", true).to_string(),
                 std::string("wsl.exe --manage Ubuntu --set-sparse true"));
        CHECK_EQ(wsl::manage_set_sparse("Ubuntu", false).to_string(),
                 std::string("wsl.exe --manage Ubuntu --set-sparse false"));
        CHECK_EQ(wsl::manage_set_default_user("Ubuntu", "hikaproj").to_string(),
                 std::string("wsl.exe --manage Ubuntu --set-default-user hikaproj"));
        CHECK_EQ(wsl::manage_resize("Ubuntu", "128GB").to_string(),
                 std::string("wsl.exe --manage Ubuntu --resize 128GB"));
    }

    section("wsl_commands.mount");
    {
        wsl::MountOptions m;
        m.disk_path = "\\\\.\\PHYSICALDRIVE1";
        CHECK_EQ(wsl::mount_disk(m).to_string(), std::string("wsl.exe --mount \\\\.\\PHYSICALDRIVE1"));
        m.vhd = true;
        m.bare = true;
        m.type = "ext4";
        m.options = "data=ordered";
        m.partition = "2";
        m.name = "myDisk";
        CHECK_EQ(wsl::mount_disk(m).to_string(),
                 std::string("wsl.exe --mount \\\\.\\PHYSICALDRIVE1 --vhd --bare --type ext4 "
                             "--options data=ordered --partition 2 --name myDisk"));
        wsl::MountOptions v;
        v.disk_path = "D:\\Disks\\data.vhdx";
        v.vhd = true;
        v.options = "data=writeback";
        CHECK_EQ(wsl::mount_disk(v).to_string(),
                 std::string("wsl.exe --mount D:\\Disks\\data.vhdx --vhd --options data=writeback"));
        CHECK_EQ(wsl::unmount().to_string(), std::string("wsl.exe --unmount"));
        CHECK_EQ(wsl::unmount("\\\\.\\PHYSICALDRIVE1").to_string(),
                 std::string("wsl.exe --unmount \\\\.\\PHYSICALDRIVE1"));
    }

    section("wsl_commands.run");
    {
        wsl::RunOptions r;
        CHECK_EQ(wsl::run(r).to_string(), std::string("wsl.exe"));
        r.distribution = "Ubuntu";
        CHECK_EQ(wsl::run(r).to_string(), std::string("wsl.exe --distribution Ubuntu"));
        r.user = "root";
        r.cd = "~/project";
        r.shell_type = "login";
        r.exec = true;
        r.command = {"bash", "-lc", "echo \"hello world\""};
        CHECK_EQ(wsl::run(r).to_string(),
                 std::string("wsl.exe --distribution Ubuntu --user root --cd ~/project "
                             "--shell-type login --exec bash -lc \"echo \\\"hello world\\\"\""));
        wsl::RunOptions s;
        s.system = true;
        s.distribution_id = "abc-123";
        CHECK_EQ(wsl::run(s).to_string(), std::string("wsl.exe --distribution-id abc-123 --system"));
        CHECK_EQ(wsl::system_shell().to_string(), std::string("wsl.exe --system"));
        CHECK_EQ(wsl::system_shell("Ubuntu").to_string(), std::string("wsl.exe --system --distribution Ubuntu"));
        CHECK_EQ(wsl::hostname_ip().to_string(), std::string("wsl.exe hostname -I"));
        CHECK_EQ(wsl::hostname_ip("Ubuntu").to_string(), std::string("wsl.exe --distribution Ubuntu hostname -I"));
    }

    section("wsl_commands.validators");
    {
        CHECK(wsl::is_valid_distro_name("Ubuntu-24.04"));
        CHECK(wsl::is_valid_distro_name("My Distro"));
        CHECK(!wsl::is_valid_distro_name(""));
        CHECK(!wsl::is_valid_distro_name("--list"));
        CHECK(!wsl::is_valid_distro_name("bad\nname"));
        CHECK(!wsl::is_valid_distro_name("bad\"name"));
        CHECK(wsl::is_valid_size_string("64GB"));
        CHECK(wsl::is_valid_size_string("512MB"));
        CHECK(wsl::is_valid_size_string("1024"));
        CHECK(wsl::is_valid_size_string("2TB"));
        CHECK(!wsl::is_valid_size_string("2.5GB"));
        CHECK(!wsl::is_valid_size_string("GB"));
        CHECK(!wsl::is_valid_size_string("10XB"));
        CHECK(wsl::is_valid_shell_type("standard"));
        CHECK(wsl::is_valid_shell_type("login"));
        CHECK(!wsl::is_valid_shell_type("bash"));
        CHECK(wsl::is_valid_network_mode("mirrored"));
        CHECK(wsl::is_valid_network_mode("NAT"));
        CHECK(!wsl::is_valid_network_mode("warp"));
        // Japanese path stays UTF-8 and is quoted when it contains spaces
        CHECK_EQ(wsl::quote_arg("C:\\Users\\\xe5\xa4\xaa\xe9\x83\x8e\\My File.tar"), std::string("\"C:\\Users\\\xe5\xa4\xaa\xe9\x83\x8e\\My File.tar\""));
    }
}

// ---------------------------------------------------------------------------
static void test_wsl_parser()
{
    section("wsl_parser.verbose_en");
    {
        std::string text =
            "  NAME                   STATE           VERSION\n"
            "* Ubuntu                 Running         2\n"
            "  Debian                 Stopped         1\n"
            "  My Very Long Distro    Stopped         2\n";
        std::vector<wsl::Distro> d = wsl::parse_list_verbose(text);
        CHECK_EQ(std::to_string(d.size()), std::string("3"));
        if (d.size() == 3) {
            CHECK_EQ(d[0].name, std::string("Ubuntu"));
            CHECK_EQ(d[0].state, std::string("Running"));
            CHECK_EQ(d[0].version, 2);
            CHECK(d[0].is_default);
            CHECK(d[0].running);
            CHECK_EQ(d[1].name, std::string("Debian"));
            CHECK_EQ(d[1].version, 1);
            CHECK(!d[1].is_default);
            CHECK(!d[1].running);
            CHECK_EQ(d[2].name, std::string("My Very Long Distro"));
        }
        CHECK_EQ(wsl::default_distro_name(d), std::string("Ubuntu"));
    }

    section("wsl_parser.verbose_ja_utf16");
    {
        std::u16string u = u"  \u540d\u524d                 \u72b6\u614b           \u30d0\u30fc\u30b8\u30e7\u30f3\n"
                           u"* Ubuntu                 \u5b9f\u884c\u4e2d         2\n"
                           u"  Debian                 \u505c\u6b62           2\n";
        std::string bytes = utf16le_bytes(u, true);
        std::vector<wsl::Distro> d = wsl::parse_list_verbose(bytes);
        CHECK_EQ(std::to_string(d.size()), std::string("2"));
        if (d.size() == 2) {
            CHECK_EQ(d[0].name, std::string("Ubuntu"));
            CHECK(d[0].running);
            CHECK(d[0].is_default);
            CHECK(!d[1].running);
            CHECK_EQ(d[1].state, std::string("\xe5\x81\x9c\xe6\xad\xa2"));
        }
    }

    section("wsl_parser.verbose_no_header");
    {
        std::u16string u = u"* Ubuntu    Running    2\n";
        std::string bytes = utf16le_bytes(u, false);
        std::vector<wsl::Distro> d = wsl::parse_list_verbose(bytes);
        CHECK_EQ(std::to_string(d.size()), std::string("1"));
        if (d.size() == 1) {
            CHECK_EQ(d[0].name, std::string("Ubuntu"));
            CHECK(d[0].is_default);
            CHECK(d[0].running);
        }
        // Localized running states
        CHECK(wsl::is_running_state("Running"));
        CHECK(wsl::is_running_state("\xe5\xae\x9f\xe8\xa1\x8c\xe4\xb8\xad"));
        CHECK(wsl::is_running_state("En cours d'ex\xc3\xa9" "cution"));
        CHECK(!wsl::is_running_state("Stopped"));
        CHECK(!wsl::is_running_state(""));
    }

    section("wsl_parser.online");
    {
        std::string text =
            "NAME            FRIENDLY NAME\n"
            "Ubuntu          Ubuntu\n"
            "Debian          Debian GNU/Linux\n"
            "Ubuntu-24.04    Ubuntu 24.04 LTS\n";
        std::vector<wsl::OnlineDistro> o = wsl::parse_list_online(text);
        CHECK_EQ(std::to_string(o.size()), std::string("3"));
        if (o.size() == 3) {
            CHECK_EQ(o[0].name, std::string("Ubuntu"));
            CHECK_EQ(o[1].friendly_name, std::string("Debian GNU/Linux"));
            CHECK_EQ(o[2].name, std::string("Ubuntu-24.04"));
            CHECK_EQ(o[2].friendly_name, std::string("Ubuntu 24.04 LTS"));
        }
    }

    section("wsl_parser.key_values");
    {
        std::u16string u = u"\u65e2\u5b9a\u306e\u30c7\u30a3\u30b9\u30c8\u30ea\u30d3\u30e5\u30fc\u30b7\u30e7\u30f3: Ubuntu\n"
                           u"\u5b9f\u884c\u4e2d\u306e\u30c7\u30a3\u30b9\u30c8\u30ea\u30d3\u30e5\u30fc\u30b7\u30e7\u30f3: Ubuntu\n"
                           u"Kernel version: 5.15.153.1\n";
        wsl::KeyValueList kv = wsl::parse_key_values(utf16le_bytes(u, true));
        CHECK_EQ(std::to_string(kv.items.size()), std::string("3"));
        CHECK_EQ(kv.get("Kernel version"), std::string("5.15.153.1"));
        CHECK(kv.has("kernel VERSION"));
        CHECK(!kv.has("missing"));
    }
}

// ---------------------------------------------------------------------------
static void test_config_ini()
{
    section("config_ini.key_defs");
    {
        const auto& w = config::key_defs(config::ConfigKind::WslConfig);
        const auto& d = config::key_defs(config::ConfigKind::WslConf);
        CHECK_EQ(std::to_string(w.size()), std::string("42"));
        CHECK_EQ(std::to_string(d.size()), std::string("19"));
        // Every key has a description key present in all 8 languages.
        for (const config::KeyDef& kd : w) {
            CHECK(i18n::has_key(kd.desc_key));
        }
        for (const config::KeyDef& kd : d) {
            CHECK(i18n::has_key(kd.desc_key));
        }
        const config::KeyDef* mem = config::find_key_def(config::ConfigKind::WslConfig, "wsl2", "memory");
        CHECK(mem != nullptr);
        if (mem) {
            CHECK(mem->type == config::ValueType::Size);
            CHECK_EQ(std::string(mem->default_value), std::string("50%"));
        }
        const config::KeyDef* sysd = config::find_key_def(config::ConfigKind::WslConf, "boot", "systemd");
        CHECK(sysd != nullptr);
        if (sysd) {
            CHECK_EQ(std::string(sysd->default_value), std::string("false"));
        }
        // Same key name in different sections resolves to distinct definitions.
        const config::KeyDef* a1 = config::find_key_def(config::ConfigKind::WslConf, "automount", "enabled");
        const config::KeyDef* a2 = config::find_key_def(config::ConfigKind::WslConf, "interop", "enabled");
        const config::KeyDef* a3 = config::find_key_def(config::ConfigKind::WslConf, "gpu", "enabled");
        CHECK(a1 && a2 && a3 && a1 != a2 && a2 != a3);
    }

    section("config_ini.validation");
    {
        using config::ConfigKind;
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "memory", "4GB"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "memory", "512MB"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "memory", "2.5GB"), std::string("invalid_size"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "memory", ""), std::string("empty"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "memory", "4\nGB"), std::string("multiline"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "localhostForwarding", "true"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "localhostForwarding", "TRUE"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "localhostForwarding", "yes"), std::string("invalid_bool"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "processors", "4"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "processors", "0"), std::string("out_of_range"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "processors", "abc"), std::string("invalid_int"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "maxCrashDumpCount", "0"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "maxCrashDumpCount", "-1"), std::string("out_of_range"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "kernelDebugPort", "70000"), std::string("out_of_range"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "networkingMode", "mirrored"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "networkingMode", "MIRRORED"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "wsl2", "networkingMode", "warp"), std::string("invalid_choice"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "experimental", "autoMemoryReclaim", "dropCache"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "experimental", "autoMemoryReclaim", "gradual"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "general", "instanceIdleTimeout", "-1"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConf, "automount", "cgroups", "v2"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConf, "automount", "cgroups", "v3"), std::string("invalid_choice"));
        CHECK_EQ(config::validate_value(ConfigKind::WslConf, "boot", "systemd", "true"), std::string());
        CHECK_EQ(config::validate_value(ConfigKind::WslConfig, "custom", "unknownKey", "anything"), std::string());
        CHECK_EQ(config::normalize_value(ConfigKind::WslConfig, "wsl2", "localhostForwarding", "TRUE"), std::string("true"));
        CHECK_EQ(config::normalize_value(ConfigKind::WslConfig, "wsl2", "networkingMode", "MIRRORED"), std::string("mirrored"));
        CHECK_EQ(config::normalize_value(ConfigKind::WslConfig, "experimental", "autoMemoryReclaim", "DROPcache"), std::string("dropCache"));
    }

    section("config_ini.roundtrip");
    {
        std::string original =
            "# my settings\n"
            "[wsl2]\n"
            "memory=8GB\n"
            "processors = 4\n"
            "customKey=keep-me\n"
            "\n"
            "[my-section]\n"
            "foo = bar\n"
            "\n"
            "[experimental]\n"
            "sparseVhd=true\n";
        config::IniDoc doc = config::IniDoc::parse(original);
        CHECK_EQ(doc.serialize(), original);
        CHECK_EQ(doc.get("wsl2", "memory"), std::string("8GB"));
        CHECK_EQ(doc.get("WSL2", "PROCESSORS"), std::string("4"));
        CHECK_EQ(doc.get("wsl2", "customKey"), std::string("keep-me"));
        CHECK_EQ(doc.get("my-section", "foo"), std::string("bar"));
        CHECK(!doc.has("wsl2", "swap"));

        // Modify an existing key, keeping everything else intact.
        doc.set("wsl2", "memory", "16GB");
        CHECK_EQ(doc.get("wsl2", "memory"), std::string("16GB"));
        CHECK_EQ(doc.serialize(), std::string("# my settings\n[wsl2]\nmemory=16GB\nprocessors = 4\ncustomKey=keep-me\n\n[my-section]\nfoo = bar\n\n[experimental]\nsparseVhd=true\n"));

        // Add missing key into existing section.
        doc.set("wsl2", "swap", "4GB");
        CHECK(doc.has("wsl2", "swap"));
        CHECK_EQ(doc.get("wsl2", "swap"), std::string("4GB"));
        // Unknown section preserved.
        CHECK_EQ(doc.get("my-section", "foo"), std::string("bar"));

        // Add new section and key.
        doc.set("general", "instanceIdleTimeout", "30000");
        CHECK_EQ(doc.get("general", "instanceIdleTimeout"), std::string("30000"));
        std::string out = doc.serialize();
        CHECK(out.find("[general]\ninstanceIdleTimeout=30000") != std::string::npos);

        // Remove key.
        CHECK(doc.remove("wsl2", "customKey"));
        CHECK(!doc.has("wsl2", "customKey"));
        CHECK(!doc.remove("wsl2", "customKey"));

        // Quoted values are returned unquoted.
        config::IniDoc q = config::IniDoc::parse("[automount]\noptions = \"metadata,uid=1000\"\n");
        CHECK_EQ(q.get("automount", "options"), std::string("metadata,uid=1000"));
        CHECK_EQ(q.serialize(), std::string("[automount]\noptions = \"metadata,uid=1000\"\n"));

        // BOM is stripped and CRLF accepted.
        config::IniDoc b = config::IniDoc::parse("\xEF\xBB\xBF[wsl2]\r\nmemory=2GB\r\n");
        CHECK_EQ(b.get("wsl2", "memory"), std::string("2GB"));

        // validate_doc catches invalid existing values.
        config::IniDoc bad = config::IniDoc::parse("[wsl2]\nprocessors=abc\n");
        CHECK_EQ(config::validate_doc(config::ConfigKind::WslConfig, bad), std::string("wsl2.processors:invalid_int"));
        config::IniDoc good = config::IniDoc::parse("[wsl2]\nprocessors=4\nmemory=4GB\n[unknown]\nx=1\n");
        CHECK_EQ(config::validate_doc(config::ConfigKind::WslConfig, good), std::string());
    }
}

// ---------------------------------------------------------------------------
static void test_template_store()
{
    section("templates.detect");
    CHECK(templates::detect_kind("ubuntu.tar") == templates::TemplateKind::Tar);
    CHECK(templates::detect_kind("ubuntu.tar.gz") == templates::TemplateKind::TarGz);
    CHECK(templates::detect_kind("ubuntu.TAR.XZ") == templates::TemplateKind::TarXz);
    CHECK(templates::detect_kind("ubuntu.tgz") == templates::TemplateKind::TarGz);
    CHECK(templates::detect_kind("ubuntu.wsl") == templates::TemplateKind::Wsl);
    CHECK(templates::detect_kind("ext4.vhdx") == templates::TemplateKind::Vhdx);
    CHECK(templates::detect_kind("notes.txt") == templates::TemplateKind::Unknown);
    CHECK(templates::is_supported_template("Alpine-3.20.tar.gz"));
    CHECK(!templates::is_supported_template("readme.md"));
    CHECK_EQ(templates::suggest_distro_name("C:\\Downloads\\Ubuntu 24.04.tar.gz"), std::string("Ubuntu-24.04"));
    CHECK_EQ(templates::suggest_distro_name("alpine-minirootfs-3.20-x86_64.tar.xz"), std::string("alpine-minirootfs-3.20-x86_64"));
    CHECK_EQ(templates::suggest_distro_name("ext4.vhdx"), std::string("ext4"));
    CHECK_EQ(templates::suggest_distro_name(".wsl"), std::string("Imported"));

    section("templates.store");
    fs::path tmp = make_temp_dir("templates");
    fs::path store = tmp / "store";
    fs::path inbox = tmp / "inbox";
    fs::create_directories(inbox);
    write_text_file(inbox / "alpine.tar.gz", "fake-alpine");
    write_text_file(inbox / "ubuntu.tar", "fake-ubuntu");
    write_text_file(tmp / "ext.vhdx", "fake-vhdx");

    CHECK(templates::ensure_dir(store.u8string()));
    CHECK(templates::scan(store.u8string()).empty());

    std::string err;
    std::string added1 = templates::add_copy(store.u8string(), (inbox / "alpine.tar.gz").u8string(), &err);
    CHECK(!added1.empty());
    CHECK_EQ(std::to_string(fs::file_size(fs::u8path(added1))), std::string("11"));
    // Same file again gets a deduplicated name.
    std::string added2 = templates::add_copy(store.u8string(), (inbox / "alpine.tar.gz").u8string(), &err);
    CHECK(added2 != added1);
    CHECK(added2.find("alpine (2).tar.gz") != std::string::npos);

    // Short .tgz name with a token suffix is deduplicated without error.
    write_text_file(inbox / "a.tgz", "x");
    std::string tgz1 = templates::add_copy(store.u8string(), (inbox / "a.tgz").u8string(), &err);
    std::string tgz2 = templates::add_copy(store.u8string(), (inbox / "a.tgz").u8string(), &err);
    CHECK(!tgz1.empty() && !tgz2.empty() && tgz1 != tgz2);
    CHECK(tgz2.find("a (2).tgz") != std::string::npos);
    templates::remove(store.u8string(), tgz1, &err);
    templates::remove(store.u8string(), tgz2, &err);

    // Unsupported type is rejected.
    write_text_file(tmp / "bad.txt", "x");
    err.clear();
    CHECK(templates::add_copy(store.u8string(), (tmp / "bad.txt").u8string(), &err).empty());
    CHECK_EQ(err, std::string("unsupported_type"));

    // Reference to an external file.
    err.clear();
    CHECK(templates::add_reference(store.u8string(), (tmp / "ext.vhdx").u8string(), &err));
    CHECK(templates::add_reference(store.u8string(), (tmp / "ext.vhdx").u8string(), &err)); // idempotent
    std::vector<std::string> refs = templates::load_references(store.u8string());
    CHECK_EQ(std::to_string(refs.size()), std::string("1"));

    std::vector<templates::TemplateInfo> items = templates::scan(store.u8string());
    CHECK_EQ(std::to_string(items.size()), std::string("3"));
    bool has_ref = false;
    bool has_copy = false;
    for (const auto& it : items) {
        if (it.name == "ext.vhdx" && it.is_reference) has_ref = true;
        if (it.name == "alpine.tar.gz" && !it.is_reference) has_copy = true;
        CHECK(it.size_bytes > 0);
    }
    CHECK(has_ref);
    CHECK(has_copy);

    std::vector<templates::TemplateInfo> found = templates::search(items, "ALPINE");
    CHECK_EQ(std::to_string(found.size()), std::string("2"));
    CHECK_EQ(std::to_string(templates::search(items, "vhdx").size()), std::string("1"));
    CHECK_EQ(std::to_string(templates::search(items, "").size()), std::string("3"));

    // Remove a reference (file must remain on disk).
    err.clear();
    CHECK(templates::remove(store.u8string(), (tmp / "ext.vhdx").u8string(), &err));
    CHECK(fs::exists(tmp / "ext.vhdx"));
    CHECK_EQ(std::to_string(templates::scan(store.u8string()).size()), std::string("2"));

    // Remove a copied file.
    err.clear();
    CHECK(templates::remove(store.u8string(), added2, &err));
    CHECK(!fs::exists(fs::u8path(added2)));

    // Removing a file outside the store is refused.
    err.clear();
    CHECK(!templates::remove(store.u8string(), (inbox / "ubuntu.tar").u8string(), &err));
    CHECK_EQ(err, std::string("outside_store"));
    CHECK(fs::exists(inbox / "ubuntu.tar"));

    // Missing store scans to empty list.
    CHECK(templates::scan((tmp / "does-not-exist").u8string()).empty());

    std::error_code ec;
    fs::remove_all(tmp, ec);
}

// ---------------------------------------------------------------------------
static void test_app_settings()
{
    section("settings");
    app::AppSettings def = app::default_settings("C:/Users/hika");
    CHECK_EQ(def.template_dir, std::string("C:/Users/hika/WSLTemplates"));
    CHECK_EQ(def.install_dir, std::string("C:/Users/hika/WSL"));
    CHECK_EQ(def.language, std::string("ja"));
    CHECK_EQ(def.terminal, std::string("wt.exe"));
    CHECK(def.minimize_to_tray);
    CHECK(!def.autostart);

    app::AppSettings s = def;
    s.language = "fr";
    s.template_dir = "D:\\Templates";
    s.install_dir = "E:\\WSL";
    s.terminal = "pwsh.exe";
    s.minimize_to_tray = false;
    s.autostart = true;
    s.start_minimized = true;
    s.show_tray_notifications = false;
    s.confirm_destructive = false;
    std::string text = app::serialize_settings(s);
    app::AppSettings parsed = app::parse_settings(text, def);
    CHECK_EQ(parsed.language, s.language);
    CHECK_EQ(parsed.template_dir, s.template_dir);
    CHECK_EQ(parsed.install_dir, s.install_dir);
    CHECK_EQ(parsed.terminal, s.terminal);
    CHECK_EQ(parsed.minimize_to_tray, s.minimize_to_tray);
    CHECK_EQ(parsed.autostart, s.autostart);
    CHECK_EQ(parsed.start_minimized, s.start_minimized);
    CHECK_EQ(parsed.show_tray_notifications, s.show_tray_notifications);
    CHECK_EQ(parsed.confirm_destructive, s.confirm_destructive);

    // Unknown keys ignored, BOM and comments accepted.
    app::AppSettings p2 = app::parse_settings("\xEF\xBB\xBF# comment\nlanguage=en\nunknown=1\nminimize_to_tray=0\n", def);
    CHECK_EQ(p2.language, std::string("en"));
    CHECK(!p2.minimize_to_tray);

    CHECK(app::is_supported_terminal("wt.exe"));
    CHECK(app::is_supported_terminal("cmd.exe"));
    CHECK(!app::is_supported_terminal("xterm"));

    fs::path tmp = make_temp_dir("settings");
    std::string path = app::settings_file_path(tmp.u8string());
    app::AppSettings loaded = def;
    CHECK(!app::load_settings(path, &loaded));
    CHECK(app::save_settings(path, s));
    CHECK(app::load_settings(path, &loaded));
    CHECK_EQ(loaded.language, std::string("fr"));
    CHECK_EQ(loaded.terminal, std::string("pwsh.exe"));
    CHECK(!loaded.minimize_to_tray && loaded.autostart);
    CHECK_EQ(def.theme, std::string("system"));
    s.theme = "dark";
    app::AppSettings parsed_theme = app::parse_settings(app::serialize_settings(s), def);
    CHECK_EQ(parsed_theme.theme, std::string("dark"));
    CHECK_EQ(app::parse_settings("theme=LIGHT\n", def).theme, std::string("light"));
    CHECK_EQ(app::parse_settings("theme=bogus\n", def).theme, std::string("system"));
    std::error_code ec;
    fs::remove_all(tmp, ec);
}

// ---------------------------------------------------------------------------
static void test_tray_model()
{
    section("tray.args");
    {
        tray::StartupOptions o = tray::parse_startup_args({"WSL GUI Manager.exe"});
        CHECK(!o.tray && !o.minimized && !o.show_help && !o.show_version);
        o = tray::parse_startup_args({"app.exe", "--tray"});
        CHECK(o.tray);
        o = tray::parse_startup_args({"app.exe", "--tray", "--minimized"});
        CHECK(o.tray && o.minimized);
        o = tray::parse_startup_args({"app.exe", "--version"});
        CHECK(o.show_version);
        o = tray::parse_startup_args({"app.exe", "--help"});
        CHECK(o.show_help);
        o = tray::parse_startup_args({"app.exe", "--quit"});
        CHECK(o.quit && !o.tray && !o.minimized);
        CHECK(tray::startup_usage("app.exe").find("--quit") != std::string::npos);
        o = tray::parse_startup_args({"app.exe", "--distro", "Ubuntu", "--tray"});
        CHECK_EQ(o.distro, std::string("Ubuntu"));
        CHECK(o.tray);
        o = tray::parse_startup_args({"app.exe", "--unknown", "value"});
        CHECK(!o.tray && o.distro.empty());
        CHECK(tray::startup_usage("app.exe").find("--tray") != std::string::npos);
    }

    section("tray.menu");
    {
        std::vector<tray::TrayDistro> distros = {
            {"Debian", false, false},
            {"Ubuntu", true, true},
            {"Arch", false, false},
        };
        tray::TrayMenu menu = tray::build_menu(distros);
        CHECK(menu.any_running);
        CHECK_EQ(menu.running_count, 1);
        CHECK_EQ(menu.distro_count, 3);
        CHECK(!menu.items.empty());
        CHECK_EQ(std::to_string(menu.items.front().cmd == tray::TrayCommand::OpenWindow ? 1 : 0), std::string("1"));
        CHECK_EQ(menu.items.front().label_key, std::string("tray.open"));
        // Default distro comes first among distro submenus.
        const tray::TrayItem* first_sub = nullptr;
        const tray::TrayItem* stop_all = nullptr;
        const tray::TrayItem* exit_item = nullptr;
        const tray::TrayItem* open_item = nullptr;
        int sub_count = 0;
        int separators = 0;
        for (const auto& it : menu.items) {
            if (it.kind == tray::ItemKind::Submenu) {
                if (!first_sub) first_sub = &it;
                ++sub_count;
            }
            if (it.kind == tray::ItemKind::Separator) ++separators;
            if (it.id == tray::kIdStopAll) stop_all = &it;
            if (it.id == tray::kIdExit) exit_item = &it;
            if (it.id == tray::kIdOpenWindow) open_item = &it;
        }
        CHECK(open_item != nullptr);
        CHECK(stop_all != nullptr && stop_all->enabled);
        CHECK(exit_item != nullptr && exit_item->enabled);
        CHECK_EQ(sub_count, 4); // 3 distro submenus + theme submenu
        CHECK(separators >= 4);
        CHECK(menu.items.back().cmd == tray::TrayCommand::Exit);
        CHECK(first_sub != nullptr);
        if (first_sub) {
            CHECK_EQ(first_sub->label_key, std::string("Ubuntu"));
            CHECK(first_sub->literal_label);
            CHECK_EQ(std::to_string(first_sub->children.size()), std::string("4"));
            const auto& kids = first_sub->children;
            CHECK(kids[0].cmd == tray::TrayCommand::DistroTerminal && kids[0].enabled);
            CHECK(kids[1].cmd == tray::TrayCommand::DistroStart && !kids[1].enabled); // already running
            CHECK(kids[2].cmd == tray::TrayCommand::DistroStop && kids[2].enabled);
            CHECK(kids[3].cmd == tray::TrayCommand::DistroExplore && kids[3].enabled);
            CHECK_EQ(kids[0].distro, std::string("Ubuntu"));
            // Find by id and decode.
            const tray::TrayItem* found = tray::find_item(menu, kids[2].id);
            CHECK(found != nullptr && found->cmd == tray::TrayCommand::DistroStop);
            std::string distro;
            CHECK(tray::decode_command_id(kids[2].id, &distro, menu.distro_count) == tray::TrayCommand::DistroStop);
        }
        // Second submenu (Arch, stopped): Start enabled, Stop disabled.
        int idx = 0;
        for (const auto& it : menu.items) {
            if (it.kind == tray::ItemKind::Submenu) {
                if (idx == 1) {
                    CHECK_EQ(it.label_key, std::string("Arch"));
                    CHECK(it.children[1].enabled);
                    CHECK(!it.children[2].enabled);
                }
                ++idx;
            }
        }
        std::string d;
        CHECK(tray::decode_command_id(tray::kIdOpenWindow, &d, 3) == tray::TrayCommand::OpenWindow);
        CHECK(tray::decode_command_id(tray::kIdStopAll, &d, 3) == tray::TrayCommand::StopAll);
        CHECK(tray::decode_command_id(tray::kIdTemplates, &d, 3) == tray::TrayCommand::OpenTemplates);
        CHECK(tray::decode_command_id(tray::kIdSettings, &d, 3) == tray::TrayCommand::OpenSettings);
        CHECK(tray::decode_command_id(tray::kIdExit, &d, 3) == tray::TrayCommand::Exit);
        CHECK(tray::decode_command_id(tray::kIdThemeSystem, &d, 3) == tray::TrayCommand::ThemeSystem);
        CHECK(tray::decode_command_id(tray::kIdThemeLight, &d, 3) == tray::TrayCommand::ThemeLight);
        CHECK(tray::decode_command_id(tray::kIdThemeDark, &d, 3) == tray::TrayCommand::ThemeDark);
        const tray::TrayItem* theme_sub = tray::find_item(menu, tray::kIdThemeDark);
        CHECK(theme_sub != nullptr && theme_sub->cmd == tray::TrayCommand::ThemeDark);
        CHECK(tray::decode_command_id(99999, &d, 3) == tray::TrayCommand::None);
    }

    section("tray.menu_empty");
    {
        tray::TrayMenu menu = tray::build_menu({});
        CHECK(!menu.any_running);
        CHECK_EQ(menu.distro_count, 0);
        const tray::TrayItem* none_item = tray::find_item(menu, tray::kIdNoDistros);
        CHECK(none_item != nullptr);
        if (none_item) {
            CHECK(!none_item->enabled);
            CHECK_EQ(std::string(none_item->label_key), std::string("tray.no_distros"));
        }
        const tray::TrayItem* stop_all = tray::find_item(menu, tray::kIdStopAll);
        CHECK(stop_all != nullptr && !stop_all->enabled);
    }

    section("tray.autostart_and_scripts");
    {
        CHECK_EQ(tray::autostart_command_line("C:\\Program Files\\WSL GUI Manager\\WSL GUI Manager.exe"),
                 std::string("\"C:\\Program Files\\WSL GUI Manager\\WSL GUI Manager.exe\" --tray"));
        CHECK_EQ(tray::autostart_command_line("C:\\Tools\\wslgm.exe"), std::string("C:\\Tools\\wslgm.exe --tray"));
        std::string script = tray::build_compact_script("C:\\Users\\o'brien\\ext4.vhdx");
        CHECK(script.find("Optimize-VHD -Path $vhd -Mode Full") != std::string::npos);
        CHECK(script.find("diskpart /s $tmp") != std::string::npos);
        CHECK(script.find("C:\\Users\\o''brien\\ext4.vhdx") != std::string::npos);
        CHECK(script.find("wsl.exe --shutdown") != std::string::npos);
        CHECK(tray::build_list_disks_command().find("Win32_DiskDrive") != std::string::npos);
    }
}

// ---------------------------------------------------------------------------
static bool contains_emoji_like(unsigned cp)
{
    // Broad ranges covering emoji, pictographs, dingbats, symbols and variation selectors.
    if (cp >= 0x1F000 && cp <= 0x1FAFF) return true;
    if (cp >= 0x2600 && cp <= 0x27BF) return true;
    if (cp >= 0x2300 && cp <= 0x23FF) return true;
    if (cp >= 0x2B00 && cp <= 0x2BFF) return true;
    if (cp == 0xFE0F || cp == 0x200D) return true;
    if (cp >= 0x1F1E6 && cp <= 0x1F1FF) return true;
    return false;
}

static std::set<std::string> placeholders(const std::string& s)
{
    std::set<std::string> out;
    for (size_t i = 0; i + 2 < s.size(); ++i) {
        if (s[i] == '{' && s[i + 2] == '}' && s[i + 1] >= '0' && s[i + 1] <= '9') {
            out.insert(s.substr(i, 3));
        }
    }
    return out;
}

static void test_i18n()
{
    section("i18n");
    const auto& langs = i18n::languages();
    CHECK_EQ(std::to_string(langs.size()), std::string("8"));
    CHECK_EQ(i18n::from_code("ja") == i18n::Lang::Ja ? 1 : 0, 1);
    CHECK_EQ(i18n::from_code("zh-CN") == i18n::Lang::ZhCN ? 1 : 0, 1);
    CHECK_EQ(i18n::from_code("zh-TW") == i18n::Lang::ZhTW ? 1 : 0, 1);
    CHECK_EQ(i18n::from_code("de") == i18n::Lang::De ? 1 : 0, 1);
    CHECK_EQ(i18n::from_code("unknown", i18n::Lang::Fr) == i18n::Lang::Fr ? 1 : 0, 1);
    CHECK_EQ(i18n::detect_from_langid(0x0411) == i18n::Lang::Ja ? 1 : 0, 1);
    CHECK_EQ(i18n::detect_from_langid(0x0804) == i18n::Lang::ZhCN ? 1 : 0, 1);
    CHECK_EQ(i18n::detect_from_langid(0x0404) == i18n::Lang::ZhTW ? 1 : 0, 1);
    CHECK_EQ(i18n::detect_from_langid(0x0412) == i18n::Lang::Ko ? 1 : 0, 1);
    CHECK_EQ(i18n::detect_from_langid(0x0407) == i18n::Lang::De ? 1 : 0, 1);

    std::set<std::string> seen;
    size_t missing = 0;
    size_t emoji = 0;
    size_t placeholder_mismatch = 0;
    size_t total_cells = 0;
    for (const char* key : i18n::all_keys()) {
        if (!seen.insert(key).second) {
            ++missing; // duplicate key
        }
        std::set<std::string> base_ph;
        for (const i18n::LangInfo& li : langs) {
            const char* val = i18n::raw(li.lang, key);
            ++total_cells;
            if (!val || val[0] == '\0') {
                ++missing;
                std::cout << "  missing: " << key << " [" << li.code << "]\n";
                continue;
            }
            std::string sv(val);
            std::set<std::string> ph = placeholders(sv);
            if (li.lang == langs[0].lang) {
                base_ph = ph;
            } else if (ph != base_ph) {
                ++placeholder_mismatch;
                std::cout << "  placeholder mismatch: " << key << " [" << li.code << "]\n";
            }
            // Decode UTF-8 for a broad emoji check.
            for (size_t i = 0; i < sv.size();) {
                unsigned char c = static_cast<unsigned char>(sv[i]);
                unsigned cp = 0;
                size_t len = 1;
                if (c < 0x80) { cp = c; len = 1; }
                else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
                else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
                else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 4; }
                for (size_t k = 1; k < len && i + k < sv.size(); ++k) {
                    cp = (cp << 6) | (static_cast<unsigned char>(sv[i + k]) & 0x3F);
                }
                if (contains_emoji_like(cp)) {
                    ++emoji;
                    std::cout << "  emoji-like U+" << std::hex << cp << std::dec << " in " << key << " [" << li.code << "]\n";
                }
                i += len;
            }
        }
    }
    std::cout << "  keys=" << i18n::all_keys().size() << " cells=" << total_cells << "\n";
    CHECK_EQ(std::to_string(missing), std::string("0"));
    CHECK_EQ(std::to_string(emoji), std::string("0"));
    CHECK_EQ(std::to_string(placeholder_mismatch), std::string("0"));
    CHECK(i18n::all_keys().size() >= 300);
    CHECK(i18n::raw(i18n::Lang::Ja, "no.such.key") == nullptr);
    CHECK_EQ(std::string(i18n::tr(i18n::Lang::En, "no.such.key")), std::string("no.such.key"));
    CHECK_EQ(i18n::trf(i18n::Lang::Ja, "dash.summary", {"3", "1"}),
             std::string("ディストリビューション 3 個 / 稼働中 1 個"));
    CHECK_EQ(i18n::trf(i18n::Lang::En, "msg.confirm_unregister", {"Ubuntu"}),
             std::string("Unregister distribution 'Ubuntu'? All data and settings will be permanently deleted. Continue?"));
    CHECK_EQ(std::string(i18n::code(i18n::Lang::ZhTW)), std::string("zh-TW"));
    CHECK_EQ(std::string(i18n::native_name(i18n::Lang::Ko)), std::string("한국어"));
}


// ---------------------------------------------------------------------------
static void test_theme()
{
    section("theme");
    using wsltheme::Mode;
    CHECK(wsltheme::parse_mode("system") == Mode::System);
    CHECK(wsltheme::parse_mode("Light") == Mode::Light);
    CHECK(wsltheme::parse_mode(" DARK ") == Mode::Dark);
    CHECK(wsltheme::parse_mode("auto") == Mode::System);
    CHECK(wsltheme::parse_mode("nope") == Mode::System);
    CHECK(wsltheme::parse_mode("nope", Mode::Dark) == Mode::Dark);
    CHECK_EQ(std::string(wsltheme::mode_code(Mode::System)), std::string("system"));
    CHECK_EQ(std::string(wsltheme::mode_code(Mode::Light)), std::string("light"));
    CHECK_EQ(std::string(wsltheme::mode_code(Mode::Dark)), std::string("dark"));
    CHECK_EQ(std::string(wsltheme::mode_key(Mode::Dark)), std::string("theme.dark"));
    CHECK_EQ(wsltheme::normalize_mode("bogus"), std::string("system"));
    CHECK(!wsltheme::resolve_dark(Mode::System, false));
    CHECK(wsltheme::resolve_dark(Mode::System, true));
    CHECK(!wsltheme::resolve_dark(Mode::Light, true));
    CHECK(wsltheme::resolve_dark(Mode::Dark, false));
    CHECK(wsltheme::next_mode(Mode::System) == Mode::Light);
    CHECK(wsltheme::next_mode(Mode::Light) == Mode::Dark);
    CHECK(wsltheme::next_mode(Mode::Dark) == Mode::System);
}

// ---------------------------------------------------------------------------
static void test_layout()
{
    section("layout");
    using namespace uilayout;
    CHECK_EQ(scale_px(10, 96), 10);
    CHECK_EQ(scale_px(10, 144), 15);
    CHECK_EQ(scale_px(10, 192), 20);
    CHECK_EQ(scale_px(1, 144), 2);

    const int dpis[] = {96, 120, 144, 192};
    const int widths[] = {900, 1024, 1180, 1440, 1920};
    const int heights[] = {600, 760, 900, 1080};
    for (int dpi : dpis) {
        for (int wl : widths) {
            for (int hl : heights) {
                int w = scale_px(wl, dpi);
                int h = scale_px(hl, dpi);
                for (int expanded = 0; expanded < 2; ++expanded) {
                    FrameLayout f = frame_layout(w, h, dpi, expanded != 0, wl < 1040);
                    CHECK(f.sidebar_w > 0);
                    CHECK(f.header.x >= f.sidebar_w);
                    CHECK(f.header.right() <= w);
                    CHECK(f.body.x == f.header.x);
                    CHECK(f.body.w == f.header.w);
                    CHECK(f.body.y > f.header.y);
                    CHECK(f.body.bottom() <= f.dock.y);
                    CHECK(f.dock.bottom() <= h);
                    CHECK(!f.header.intersects(f.dock));
                    CHECK(!f.body.intersects(f.dock));
                    CHECK(!f.header.intersects(f.body));

                    // Font-metric heights passed by the UI layer are respected.
                    int hh = scale_px(64, dpi);
                    int dh = expanded ? scale_px(190, dpi) : scale_px(58, dpi);
                    FrameLayout fm = frame_layout(w, h, dpi, expanded != 0, wl < 1040, hh, dh);
                    CHECK_EQ(fm.header.h, hh);
                    CHECK_EQ(fm.dock.h, dh);
                    CHECK(fm.body.y >= fm.header.bottom());
                    CHECK(fm.body.bottom() <= fm.dock.y);
                    CHECK(fm.dock.bottom() <= h);
                    CHECK(fm.body.h >= 0);

                    // 8 nav items stay above the theme button.
                    Rect last_nav = sidebar_nav_item(f.sidebar_w, h, kNavItemCount - 1, dpi);
                    Rect theme_btn = sidebar_theme_button(f.sidebar_w, h, dpi);
                    Rect status = sidebar_status_area(f.sidebar_w, h, dpi);
                    CHECK(last_nav.bottom() <= theme_btn.y);
                    CHECK(!theme_btn.intersects(status));
                    CHECK(status.bottom() <= h);
                    for (int i = 0; i < kNavItemCount; ++i) {
                        Rect a = sidebar_nav_item(f.sidebar_w, h, i, dpi);
                        CHECK(a.right() <= f.sidebar_w);
                        if (i > 0) {
                            Rect b = sidebar_nav_item(f.sidebar_w, h, i - 1, dpi);
                            CHECK(!a.intersects(b));
                            CHECK(a.y > b.y);
                        }
                    }
                    // KPI cards never overlap and stay within the body width
                    // (height is derived from font metrics in the UI).
                    int gap = scale_px(12, dpi);
                    int kh = scale_px(80, dpi);
                    std::vector<Rect> k = kpi_rects(0, 0, f.body.w, dpi, gap, kh);
                    CHECK_EQ(std::to_string(k.size()), std::string("4"));
                    int total_h = kpi_total_height(f.body.w, dpi, gap, kh);
                    for (size_t i = 0; i < k.size(); ++i) {
                        CHECK_EQ(k[i].h, kh);
                        CHECK(k[i].x >= 0);
                        CHECK(k[i].right() <= f.body.w);
                        CHECK(k[i].bottom() <= total_h);
                        for (size_t j = i + 1; j < k.size(); ++j) {
                            CHECK(!k[i].intersects(k[j]));
                        }
                    }
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Source audit: every offscreen bitmap is initialised with a background fill
// before anything is drawn, and no GDI+ custom-painted control remains.
static fs::path find_repo_root()
{
    fs::path here = fs::path(__FILE__).parent_path();
    std::error_code ec;
    for (int up = 0; up < 4; ++up) {
        fs::path candidate = fs::weakly_canonical(here, ec);
        if (fs::exists(candidate / "src" / "core" / "i18n.cpp")) return candidate;
        here = here / "..";
    }
    for (const char* cand : {".", "..", "../..", "wsl-gui-manager"}) {
        if (fs::exists(fs::path(cand) / "src" / "core" / "i18n.cpp")) return fs::path(cand);
    }
    return fs::path();
}

static void test_ui_source_audit()
{
    section("ui.source_audit");
    fs::path root = find_repo_root();
    CHECK(!root.empty());
    if (root.empty()) return;
    std::error_code ec;
    int bitmaps = 0;
    int unfilled = 0;
    int gdiplus = 0;
    int old_custom_classes = 0;
    for (const auto& entry : fs::directory_iterator(root / "src" / "ui", ec)) {
        std::string ext = entry.path().extension().string();
        if (ext != ".cpp" && ext != ".h") continue;
        std::ifstream in(entry.path(), std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (content.find("Gdiplus") != std::string::npos) ++gdiplus;
        if (content.find("FluentButton") != std::string::npos || content.find("FluentToggle") != std::string::npos)
            ++old_custom_classes;
        std::vector<std::string> lines;
        {
            std::string cur;
            for (char c : content) {
                if (c == '\n') {
                    lines.push_back(cur);
                    cur.clear();
                } else {
                    cur.push_back(c);
                }
            }
            if (!cur.empty()) lines.push_back(cur);
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            if (lines[i].find("CreateCompatibleBitmap") == std::string::npos) continue;
            ++bitmaps;
            bool filled = false;
            for (size_t j = i; j < lines.size() && j <= i + 30; ++j) {
                if (lines[j].find("FillRect(") != std::string::npos ||
                    lines[j].find("gdi_fill(") != std::string::npos) {
                    filled = true;
                    break;
                }
            }
            if (!filled) {
                ++unfilled;
                std::cout << "  unfilled CreateCompatibleBitmap in " << entry.path().filename().string() << ":" << (i + 1) << "\n";
            }
        }
    }
    std::cout << "  offscreen bitmaps=" << bitmaps << " unfilled=" << unfilled << "\n";
    CHECK(bitmaps >= 2);
    CHECK_EQ(std::to_string(unfilled), std::string("0"));
    CHECK_EQ(std::to_string(gdiplus), std::string("0"));
    CHECK_EQ(std::to_string(old_custom_classes), std::string("0"));

    // Standard Win32 button class (WC_BUTTONW) is used for buttons and check boxes.
    std::ifstream fh(root / "src" / "ui" / "fluent.h");
    std::string fhs((std::istreambuf_iterator<char>(fh)), std::istreambuf_iterator<char>());
    CHECK(fhs.find("kButtonClass = L\"BUTTON\"") != std::string::npos);
    CHECK(fhs.find("kToggleClass = L\"BUTTON\"") != std::string::npos);
}

static void test_i18n_ui_refs()
{
    section("i18n.refs");
    // Scan the UI sources for string literals shaped like i18n keys and verify every key exists.
    fs::path root;
    fs::path here = fs::path(__FILE__).parent_path();
    std::error_code ec;
    for (int up = 0; up < 4 && root.empty(); ++up) {
        fs::path candidate = fs::weakly_canonical(here, ec);
        if (fs::exists(candidate / "src" / "core" / "i18n.cpp")) {
            root = candidate;
        }
        here = here / "..";
    }
    if (root.empty()) {
        // Fallback: common repository-relative locations.
        for (const char* cand : {".", "..", "../..", "wsl-gui-manager"}) {
            if (fs::exists(fs::path(cand) / "src" / "core" / "i18n.cpp")) {
                root = fs::path(cand);
                break;
            }
        }
    }
    CHECK(!root.empty());
    if (root.empty()) return;
    std::set<std::string> skipped_suffixes = {
        "exe", "dll", "ini", "ico", "png", "svg", "txt", "conf", "ps1", "tar", "gz", "zip", "vhd", "vhdx",
        "wslconfig", "localhost", "manifest", "yml", "md", "json", "xml", "html", "css", "js", "log", "tmp",
        "bak", "lnk", "bat", "cmd", "sh", "py", "cpp", "h", "rc", "res", "obj", "o", "a", "lib", "dat", "bin",
    };
    int checked = 0;
    int missing = 0;
    for (const char* rel : {"src/ui", "src/core/tray_model.cpp"}) {
        fs::path dir = root / rel;
        std::vector<fs::path> files;
        if (fs::is_directory(dir, ec)) {
            for (const auto& entry : fs::directory_iterator(dir, ec)) {
                std::string ext = entry.path().extension().string();
                if (ext == ".cpp" || ext == ".h") files.push_back(entry.path());
            }
        } else if (fs::exists(dir, ec)) {
            files.push_back(dir);
        }
        for (const fs::path& file : files) {
            if (file.filename() == "i18n.cpp") continue;
            std::ifstream in(file, std::ios::binary);
            std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            for (size_t i = 0; i < content.size(); ++i) {
                if (content[i] != '"') continue;
                if (i > 0 && (content[i - 1] == 'L' || content[i - 1] == 'u' || content[i - 1] == 'U')) continue;
                size_t j = i + 1;
                bool ok = true;
                while (j < content.size() && content[j] != '"' && content[j] != '\n') {
                    char c = content[j];
                    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.')) {
                        ok = false;
                        break;
                    }
                    ++j;
                }
                if (j >= content.size() || content[j] != '"') {
                    i = j;
                    continue;
                }
                std::string lit = content.substr(i + 1, j - i - 1);
                i = j;
                if (!ok || lit.size() < 3 || lit.find('.') == std::string::npos) continue;
                if (lit.back() == '.') continue;
                if (lit[0] < 'a' || lit[0] > 'z') continue;
                size_t dot = lit.rfind('.');
                std::string suffix = lit.substr(dot + 1);
                if (skipped_suffixes.count(suffix)) continue;
                ++checked;
                if (!i18n::has_key(lit.c_str())) {
                    ++missing;
                    std::cout << "  missing UI i18n key: " << lit << " (" << file.filename().string() << ")\n";
                }
            }
        }
    }
    std::cout << "  ui key refs checked=" << checked << " missing=" << missing << "\n";
    CHECK(checked >= 150);
    CHECK_EQ(std::to_string(missing), std::string("0"));
}

int main()
{
    std::cout << "WSL GUI Manager core unit tests\n";
    test_text_codec();
    test_wsl_commands();
    test_wsl_parser();
    test_config_ini();
    test_template_store();
    test_app_settings();
    test_tray_model();
    test_i18n();
    test_theme();
    test_layout();
    test_ui_source_audit();
    test_i18n_ui_refs();

    std::cout << "----------------------------------------\n";
    std::cout << "checks: " << g_checks << ", failures: " << g_failures << "\n";
    if (g_failures == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "TESTS FAILED\n";
    return 1;
}
