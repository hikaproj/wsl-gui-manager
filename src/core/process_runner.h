// WSL GUI Manager - process execution helper
// Copyright (c) 2026 Hikaproj - MIT License
#pragma once

#include <string>
#include <vector>

namespace proc {

struct ProcessResult {
    bool started = false;
    int exit_code = -1;
    bool timed_out = false;
    std::string output; // raw bytes from stdout and stderr (decode with text::decode_console)
};

// Runs a full Windows command line (UTF-8) without showing a console window.
// On non-Windows platforms a stub result with started=false is returned.
ProcessResult run_command_line(const std::string& command_line_utf8, unsigned timeout_ms = 120000);

// Runs an executable with explicit arguments (each argument is quoted safely).
ProcessResult run_args(const std::string& exe_utf8, const std::vector<std::string>& args,
                       unsigned timeout_ms = 120000);

} // namespace proc
