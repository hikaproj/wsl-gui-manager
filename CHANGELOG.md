# Changelog

All notable changes to WSL GUI Manager are documented here.

## [1.1.2] - 2026-12-23

### Fixed - broken UI on real Windows machines (critical)
- **Black buttons fixed**: the custom GDI+ `FluentButton` / `FluentToggle` controls painted translucent rounded shapes over an uninitialised `CreateCompatibleBitmap` (RGB(0,0,0)), so non-hovered buttons and corners showed black. They are replaced with the real Windows `WC_BUTTONW` class (ComCtl v6 visual styles): `BS_PUSHBUTTON` for normal actions, `BS_DEFPUSHBUTTON` for primary actions, `BS_AUTOCHECKBOX | BS_MULTILINE` for check boxes, with the `Explorer` theme in light mode and `DarkMode_Explorer` in dark mode. Hover, focus, pressed and checked states are now drawn by Windows itself.
- **Clipped text and digits fixed**: every row height, label height, button width/height, wrapped check-box height, KPI card height and header/dock height is now derived from real GDI font metrics (`GetTextMetricsW`: `tmHeight + tmExternalLeading`, `DrawTextW(DT_CALCRECT)`) and measured localized strings. Fonts are generated from the Windows system message font (`SPI_GETNONCLIENTMETRICS`).
- **Distorted icons fixed**: hand-drawn GDI+ vector sidebar icons were removed. The sidebar uses clean text navigation; the app icon is the real `assets/app.ico` resource loaded with `LoadImageW` and drawn with `DrawIconEx`.
- **Opaque offscreen drawing**: every `CreateCompatibleBitmap` surface (main frame, page host) is initialised with `FillRect` before anything is drawn. Zero unpainted bitmaps remain.
- **Dashboard standard ListView**: the custom distribution card list is replaced by a standard `WC_LISTVIEWW` report view (`Explorer` theme, full-row selection, double buffering) with columns Name / State / WSL / Default / VHDX location / Disk size and a standard action button bar (Terminal, Start, Stop, Restart, Set default, Explorer, Move..., Change WSL version..., Unregister).
- **Pages re-laid out by metrics**: Install, Transfer, Templates, Mount, Config editor, System, Settings and the CUI / prompt dialogs use measured label columns and button widths, wrapped multi-line check boxes and dynamic card heights so Japanese, English and the other six languages fit at any DPI.
- **Theme**: light/dark automatic following and manual System / Light / Dark switching retained; dark mode uses `DarkMode_Explorer` / `DarkMode_CFD` themes and explicit `WM_CTLCOLOR*` colours. Mica is no longer requested (flat background with Windows 11 rounded corners and dark title bar).

### Verification
- Unit tests (`scripts/test-linux.sh`): all checks passed (10826 checks, 0 failures), including a source audit that every offscreen bitmap is filled and no GDI+ custom control remains.
- `scripts/check-emoji.py .`: 0 emoji. `scripts/check-msix-assets.py`: OK (Version 1.1.2.0).
- Windows cross build (LLVM-MinGW, `-Wall -Wextra`): zero warnings and zero errors.
- `makensis -WX wsl-gui-manager.nsi`: zero warnings and zero errors.
- GitHub Actions (MSVC CI) on tag `v1.1.2`: success.

## [1.1.1] - 2026-12-23

### Fixed - installer and uninstaller hang (critical hotfix)
- Fixed the installer hanging forever with an empty log and a 0% progress bar. At the very start of the install section (before any `DetailPrint`) the old code ran `"$INSTDIR\WSL-GUI-Manager.exe" --quit` with `nsExec::ExecToStack` and no timeout. v1.0.0 does not understand `--quit`: it opened its GUI window instead, and `nsExec` waited for that window to exit forever.
- `StopRunningApp` (installer) and `un.StopRunningApp` (uninstaller) were rewritten:
  - `--quit` is only sent when the installed `DisplayVersion` is 1.1.0 or newer (`VersionCompare` against `1.1.0`); older or unknown versions never receive it.
  - Every external helper is bounded by `nsExec::ExecToStack /TIMEOUT=4000` and invoked from the Windows system folder (`$SYSDIR\tasklist.exe`, `$SYSDIR\taskkill.exe`): process detection (`tasklist /FI`), graceful close (`taskkill /IM ... /T`), then force kill (`taskkill /IM ... /T /F`) only when the process is still present.
  - Timeouts and errors never stop the installer; it logs the state and continues.
  - Before overwriting the EXE the installer checks that the installed file is writable and retries one bounded force kill only if it is still locked.
  - `_AddInstalledSize` now checks `FileExists` and `Errors` before `FileSeek`, so a missing file can never confuse the size calculation.
- Added 18 localized `DetailPrint` progress messages (8 languages) for every install / uninstall step: process stop, file copy, shortcuts, uninstaller creation, size measurement, registry, data removal and completion. The log and progress bar now advance from the first step.

### Added - Documentation
- `docs/code-signing-policy.md`: code signing policy for the SignPath Foundation application (SignPath.io signing statement, team roles, privacy policy) with a Japanese summary; linked from `README.md` and the v1.1.1 release notes. The SignPath Foundation application is in preparation and approval is pending, so current release builds remain unsigned.

### Verification
- Unit tests (`scripts/test-linux.sh`): all checks passed.
- `scripts/check-emoji.py .`: 0 emoji. `scripts/check-msix-assets.py`: OK (Version 1.1.1.0).
- Windows cross build (LLVM-MinGW, `-Wall -Wextra`): zero warnings and zero errors.
- `makensis -WX wsl-gui-manager.nsi`: zero warnings and zero errors.
- GitHub Actions (MSVC CI) on tag `v1.1.1`: success.

## [1.1.0] - 2026-12-23

### Added - Fluent Design UI overhaul (Win10/11 style)
- Completely redesigned native C++ interface: left navigation sidebar (220 px, compact 180 px on narrow windows) with crisp GDI+ vector line icons, active accent pill and hover states, page header with title, subtitle and right-aligned action buttons, rounded 8 px cards, KPI summary cards and rich distribution card rows.
- Light / dark theme with automatic Windows follow (reads `AppsUseLightTheme`) plus manual System / Light / Dark choice in Settings, the sidebar theme button and the tray menu.
- DWM integration (dynamically loaded `dwmapi.dll`): `DWMWA_USE_IMMERSIVE_DARK_MODE` (with pre-20H1 attribute 19 fallback), Windows 11 rounded corners (`DWMWA_WINDOW_CORNER_PREFERENCE`) and Mica backdrop request (`DWMWA_SYSTEMBACKDROP_TYPE`), graceful flat-surface fallback on unsupported builds; system accent color from `DwmGetColorizationColor` with Fluent Blue (#0067C0 light / #4CC2FF dark) fallback.
- Fluent typography hierarchy: Windows 11 `Segoe UI Variable` / Japanese `Yu Gothic UI` / CJK faces / `Segoe UI` fallback, `Cascadia Mono` / `Cascadia Code` / `Consolas` for commands and logs; 22 pt page heading, 14 pt section headings, 10 pt body, 9 pt captions; Per-Monitor V2 DPI layout verified at 100 / 125 / 150 / 200 %.
- Custom-drawn controls with GDI+ double buffering (flicker-free): Fluent buttons (Primary Accent / Secondary Surface / Subtle Ghost / Danger), animated toggle switches replacing plain checkboxes, rounded cards, pill badges, hover and pressed feedback, focus rings.
- Dashboard: KPI cards (registered / running / stopped / default WSL version), custom card-row list with status dot, default and WSL version pills, VHDX path and size, per-row Terminal / Start-Stop / Folder / More (...) buttons, search, header actions New / Refresh / Shut down all.
- Dock-style collapsible command preview and execution log panel: monospace preview with Copy, Clear and Expand / Collapse buttons, running state with indeterminate accent progress bar, colored exit-code pill.
- Scrollable page host with a slim custom scrollbar and mouse wheel support for long pages.
- Dialogs and the modal prompt use the same Fluent theme, fonts, toggle and buttons.

### Added - Installer, uninstaller and MSIX
- NSIS installer now detects existing installs via `DisplayVersion` + `WordFunc.nsh` VersionCompare and clearly branches between fresh install, update (vX.Y.Z -> v1.1.0) and reinstall/repair on a custom mode page (8 languages), keeping `%APPDATA%\WSL-GUI-Manager` settings and downloaded templates.
- Installer and uninstaller stop a running WSL GUI Manager (tray instance included) safely: graceful `--quit`, then `taskkill /T`, then `/F` fallback; autostart choice is preselected from the HKCU Run entry and kept in sync.
- Uninstaller registers `QuietUninstallString`, measured `EstimatedSize`, `Publisher=Hikaproj`, `DisplayIcon`, `InstallLocation`, `DisplayVersion`, and offers an optional "also delete settings and logs" checkbox (default: keep; templates are never deleted).
- New `--quit` CLI option asks a running instance to exit gracefully.
- Settings location migrated to `%APPDATA%\WSL-GUI-Manager\settings.ini` with one-time import of the v1.0.0 `%APPDATA%\WSLGuiManager\app_settings.ini`.
- MSIX packaging assets: `packaging/msix/AppxManifest.xml` (Identity Publisher `CN=Hikaproj`, Version `1.1.0.0`, `runFullTrust`, 8 Resource languages) and the full logo set in `packaging/msix/Assets` generated by `scripts/make-msix-assets.py`.
- `scripts/build-msix.ps1` builds the MSIX with `makeappx.exe`, with optional self-signed signing (`signtool.exe`) and certificate trust (`-Sign`, `-Trust`, `-PfxPath`); `scripts/check-msix-assets.py` validates the manifest and asset sizes.
- Updated GitHub Actions workflow (delivered as `downloads/wsl-gui-manager-build.yml`): MSVC build, ctest, emoji check, MSIX manifest/asset check, `makeappx.exe` MSIX generation and artifact upload.
- 31 new translation keys for theme, dashboard KPIs and card actions, dock labels and page subtitles added in all 8 languages (380 keys total).
- New pure-core modules with unit tests: theme mode resolution (`theme.cpp`), frame/KPI/distribution-card layout geometry (`ui_layout.cpp`), UI i18n key reference scanning, `--quit` argument and settings theme persistence.

### Verification
- Unit tests: 12,899 checks passed; 380 keys x 8 languages = 3,040 cells with zero missing entries, zero placeholder mismatches and zero emoji.
- Windows cross build (LLVM-MinGW, `-Wall -Wextra`): zero warnings and zero errors; EXE about 1.6 MB, static runtime, only Windows-shipped DLLs including `gdiplus.dll` / `UxTheme.dll`.
- NSIS installer built with `-WX`: zero warnings; fresh/update/repair branches, process stop, measured size and uninstaller data choice included.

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
