# Changelog

All notable changes to WSL GUI Manager are documented here.

## [1.0.0] - 2026-12-23

### Added
- Lightweight native Windows desktop application written in C++17 with the Win32 API (no Electron, WebView2, Qt or .NET); static runtime, single EXE of about 1.5 MB.
- Dashboard for installed WSL2 distributions: state, WSL version, default marker, VHDX location and disk size, live search, start / stop / restart / shut down all / set default / move / unregister / change WSL version, open terminal dialog (terminal app, `--user`, `--cd`, `--shell-type`, `--exec`, `--system`) and Explorer integration for `\\wsl.localhost\<Distro>`.
- Install page with searchable `wsl --list --online` and every `wsl --install` option (`--distribution`, `--name`, `--location`, `--from-file`, `--version`, `--vhd-size`, `--fixed-vhd`, `--web-download`, `--no-launch`, `--no-distribution`, `--enable-wsl1`, `--inbox`, basic `--install`) with live command preview and copy.
- Import / Export / Manage page: `--export` (tar and `--vhd`), `--import` (`--vhd`, `--version`), `--import-in-place`, `--manage` (`--move`, `--set-sparse`, `--set-default-user`, `--resize`) and a VHDX compaction script helper (`Optimize-VHD -Mode Full` with `diskpart compact vdisk` fallback, UAC elevation).
- Template store for `.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.txz`, `.tar.zst`, `.wsl` and `.vhdx` with search, copy add, reference registration (`refs.ini`), delete and one-click use from the Import or Install screen.
- Disk and VHD mount page covering `wsl --mount` (`--vhd`, `--bare`, `--type`, `--options`, `--partition`, `--name`), `wsl --unmount` and physical disk listing.
- Configuration editor for all 42 `.wslconfig` keys and 19 `wsl.conf` keys with 8-language descriptions, type and range validation, defaults, Windows 11 markers, raw file preview, comment and unknown key preservation, and `.bak` backups.
- System page: `--status`, `--version`, `--help`, `--update` (`--pre-release`, `--web-download`), `--set-default-version`, `--shutdown`, `--system`, `--debug-shell`, `hostname -I` and a custom `wsl.exe` argument runner.
- Application settings page with instant switching between 8 languages (Japanese, English, Simplified Chinese, Traditional Chinese, Korean, Spanish, French, German), template folder, default install location and terminal application selection.
- System tray residency with `Shell_NotifyIconW`: minimize or close to tray (default on), quiet balloon once per session, left-click restore, localized right-click menu with quick distribution actions, status badge icons (running / stopped), automatic restore after Explorer restart (`TaskbarCreated`).
- Autostart with Windows via `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (`--tray`), toggleable in Settings and as an installer component.
- Single instance control with a named mutex; second launch restores the existing window.
- Per-Monitor V2 DPI awareness with runtime DPI change handling.
- Original vector icon design (`assets/app-icon.svg`) rendered to multi-resolution `assets/app.ico` (16 to 256 px, 32-bit ARGB, PNG-compressed 256 px) and tray state icons (`tray-running.ico`, `tray-stopped.ico`, 16 to 48 px).
- NSIS installer with 8-language UI, license page, optional autostart component, uninstaller and version information (Publisher Hikaproj).
- Portable ZIP and source ZIP distributions.
- Documentation: Japanese README, 7 localized READMEs, WSL command coverage map against Microsoft Learn, MIT license and third-party notices.
- Portable core unit tests (384 checks) covering command generation and quoting, UTF-16LE/UTF-8 parsing, INI round-trips and validation, template store, settings persistence, tray menu model, startup arguments, autostart command and 8-language translation completeness with zero emoji.
- CMake build for MSVC and MinGW-w64, MinGW cross-build script and emoji check script.

### Verification
- Unit tests: 384 checks passed, 349 translation keys x 8 languages = 2,792 cells with zero missing entries, zero emoji.
- Windows cross build: zero warnings and zero errors with LLVM-MinGW, static linking, only standard Windows DLL imports.
- Emoji check script reports zero emoji across all text files.
- NSIS installer built with `-WX` (warnings treated as errors).
