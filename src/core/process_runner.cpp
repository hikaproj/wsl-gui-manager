// WSL GUI Manager - process execution helper
// Copyright (c) 2026 Hikaproj - MIT License
#include "process_runner.h"
#include "wsl_commands.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <algorithm>
#include <thread>
#endif

namespace proc {

#ifdef _WIN32

static std::wstring widen(const std::string& s)
{
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

ProcessResult run_command_line(const std::string& command_line_utf8, unsigned timeout_ms)
{
    ProcessResult result;
    std::wstring cmd = widen(command_line_utf8);
    if (cmd.empty()) {
        return result;
    }
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE read_pipe = nullptr;
    HANDLE write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
        return result;
    }
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;
    si.hStdInput = nullptr;

    PROCESS_INFORMATION pi{};
    DWORD flags = CREATE_NO_WINDOW;
    std::wstring mutable_cmd = cmd;
    BOOL ok = CreateProcessW(nullptr, &mutable_cmd[0], nullptr, nullptr, TRUE, flags, nullptr, nullptr, &si, &pi);
    CloseHandle(write_pipe);
    if (!ok) {
        CloseHandle(read_pipe);
        return result;
    }
    result.started = true;

    const ULONGLONG start = GetTickCount64();
    bool exit_seen = false;
    ULONGLONG exit_time = 0;
    char buffer[4096];
    for (;;) {
        DWORD available = 0;
        bool got_data = false;
        BOOL peek_ok = PeekNamedPipe(read_pipe, nullptr, 0, nullptr, &available, nullptr);
        if (!peek_ok) {
            // Pipe closed: all output has been read.
            break;
        }
        if (available > 0) {
            DWORD to_read = available < sizeof(buffer) ? available : static_cast<DWORD>(sizeof(buffer));
            DWORD bytes_read = 0;
            if (ReadFile(read_pipe, buffer, to_read, &bytes_read, nullptr) && bytes_read > 0) {
                result.output.append(buffer, bytes_read);
                got_data = true;
            }
        }
        if (!exit_seen && WaitForSingleObject(pi.hProcess, 0) == WAIT_OBJECT_0) {
            exit_seen = true;
            exit_time = GetTickCount64();
        }
        if (exit_seen && !got_data && (GetTickCount64() - exit_time) > 40) {
            // Drain anything the child wrote right before exiting, then stop.
            break;
        }
        if (timeout_ms > 0 && (GetTickCount64() - start) > timeout_ms) {
            result.timed_out = true;
            TerminateProcess(pi.hProcess, 1);
            break;
        }
        if (!got_data) {
            WaitForSingleObject(pi.hProcess, 10);
        }
    }
    DWORD exit_code = 0;
    if (GetExitCodeProcess(pi.hProcess, &exit_code)) {
        result.exit_code = static_cast<int>(exit_code);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(read_pipe);
    return result;
}

#else

ProcessResult run_command_line(const std::string& command_line_utf8, unsigned timeout_ms)
{
    (void)command_line_utf8;
    (void)timeout_ms;
    return ProcessResult();
}

#endif

ProcessResult run_args(const std::string& exe_utf8, const std::vector<std::string>& args, unsigned timeout_ms)
{
    return run_command_line(wsl::join_command_line(exe_utf8, args), timeout_ms);
}

} // namespace proc
