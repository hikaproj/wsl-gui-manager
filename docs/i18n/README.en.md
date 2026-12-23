# WSL GUI Manager (English)

A lightweight native Windows desktop app for managing WSL2. Built with C++17 and the Win32 API only (no Electron, WebView2, Qt or .NET).

- Publisher: Hikaproj
- Version: 1.1.2
- License: MIT License
- Languages: Japanese, English, Simplified Chinese, Traditional Chinese, Korean, Spanish, French, German

## What's new in v1.1.0
- v1.1.2: buttons, check boxes and the dashboard list now use standard Windows native controls with font-metric layout, fixing black buttons, clipped text/digits and distorted icons; the sidebar uses clean text navigation and the real app.ico icon.
- v1.1.1 hotfix: fixed the installer and uninstaller hanging at 0% when updating from v1.0.0. `--quit` is only sent to v1.1.0 or newer, every process-stop helper has a 4 second timeout, and each step now writes progress to the log.
- Fluent Design UI overhaul: sidebar with vector icons, page header, rounded cards, KPI cards and rich distribution card rows, animated toggle switches and custom Fluent buttons.
- Light / dark theme that follows Windows automatically or can be set to System / Light / Dark in Settings, the sidebar theme button and the tray menu; DWM dark title bar, Windows 11 rounded corners and Mica request, system accent color.
- Collapsible dock-style command preview and log panel with progress bar and colored exit-code pill; slim scrollbars for long pages.
- Installer detects fresh install / update (vX.Y.Z -> v1.1.0) / reinstall (repair), stops a running instance safely (`--quit` -> `taskkill /T` -> `/F`), keeps settings and templates; uninstaller offers optional removal of settings and logs (default: keep).
- MSIX packaging assets and scripts (`packaging/msix`, `scripts/build-msix.ps1`, `scripts/check-msix-assets.py`); unsigned .msix packages must be signed (self-signed + trusted, or Store) before install.
- New `--quit` CLI option. Settings now live in `%APPDATA%\WSL-GUI-Manager\settings.ini` (the v1.0.0 file is imported automatically on first launch).

## Features

- **Dashboard**: installed distributions with state, WSL version, default marker, VHDX location and disk size, live search, Start / Stop (`--terminate`) / Restart / Shut down all (`--shutdown`) / Set default (`--set-default`) / Move (`--manage --move`) / Unregister (`--unregister`) / Change WSL version (`--set-version`), an Open terminal dialog (terminal app, `--user`, `--cd`, `--shell-type`, `--exec`, `--system`) and Explorer access to `\\wsl.localhost\<Distro>`.
- **Install**: searchable `wsl --list --online`, and every `wsl --install` option (`--distribution`, `--name`, `--location`, `--from-file`, `--version`, `--vhd-size`, `--fixed-vhd`, `--web-download`, `--no-launch`, `--no-distribution`, `--enable-wsl1`, `--inbox`, plus the basic `--install` for machines without WSL). Command preview updates live; copy or run it.
- **Import / Export / Manage**: `--export` (tar or `--vhd`), `--import` (`--vhd`, `--version`), `--import-in-place`, and `--manage` (`--move`, `--set-sparse`, `--set-default-user`, `--resize`). Includes a VHDX compaction helper that writes an elevated PowerShell script (`Optimize-VHD -Mode Full`, or `diskpart compact vdisk` as fallback).
- **Templates**: browse, search, copy in or register by reference, and delete downloaded templates (`.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.txz`, `.tar.zst`, `.wsl`, `.vhdx`). Use a template to pre-fill the Import or Install screen.
- **Disk / VHD mount**: all `wsl --mount` options (`--vhd`, `--bare`, `--type`, `--options`, `--partition`, `--name`), `wsl --unmount` (path or all), and listing physical disks.
- **Config editor**: form-based editing of all 42 `.wslconfig` keys (`[wsl2]`, `[general]`, `[experimental]`) and 19 `wsl.conf` keys (`[automount]`, `[network]`, `[interop]`, `[user]`, `[boot]`, `[gpu]`, `[time]`) with descriptions in 8 languages, validation, default values, Windows 11 notes, raw preview, and `.bak` backups. Comments and unknown keys are preserved.
- **System**: `wsl --status`, `--version`, `--help`, `--update` (`--pre-release`, `--web-download`), `--set-default-version`, `--shutdown`, `--system`, `--debug-shell`, `hostname -I`, and a custom command runner for arbitrary `wsl.exe` arguments.
- **Application settings and notification area (tray)**:
  - Instant language switching (8 languages).
  - Template folder, default install location and terminal app selection.
  - Tray residency via `Shell_NotifyIconW`: closing (X) or minimizing keeps the app in the tray (enabled by default, toggleable), with one quiet balloon notification per session.
  - Left click / double click on the tray icon restores the window.
  - Localized right-click menu: Open window, per-distribution submenu (Open terminal, Start, Stop, Open in Explorer), Shut down all, Templates, Settings, Exit.
  - Status badge on the tray icon: green when a distribution is running, slate when all are stopped.
  - Tray icon is restored automatically after Explorer restarts (`TaskbarCreated`).
  - **Start with Windows**: writes `"WSL GUI Manager.exe" --tray` to `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (no administrator rights needed), available in Settings and as an installer component.
  - **Single instance** via named mutex `Local\WSLGuiManager.SingleInstance`; a second launch restores the existing window (silently exits when launched with `--tray`).
  - Per-Monitor V2 DPI awareness.

## Command line

| Argument | Description |
| --- | --- |
| `--tray` | Start hidden in the notification area |
| `--minimized` | Start minimized in the tray |
| `--distro <name>` | Preselect a distribution at startup |
| `--version` | Show version |
| `--help` | Show usage |

## Icons

`assets/app-icon.svg` is the original vector design (rounded slate tile, blueprint grid, terminal prompt `>_`, an accent gradient arc for WSL2 connectivity and layered window panes). `scripts/make-icon.py` renders antialiased 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px frames into `assets/app.ico` (32-bit ARGB, PNG-compressed 256 px), plus tray variants `assets/tray-running.ico` and `assets/tray-stopped.ico` for 16 / 20 / 24 / 32 / 48 px.

## Build and test

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh` cross-compiles with MinGW-w64.
- `scripts/test-linux.sh` builds and runs the portable core unit tests (384 checks: command building and quoting, UTF-16LE/UTF-8 parsing, INI round-trips and validation, template store, settings, tray model and argument parsing, 8-language i18n completeness with 349 keys / 2,792 cells and zero emoji).
- `python3 scripts/check-emoji.py .` verifies zero emoji in the repository.

## Documentation

- [WSL command coverage](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## License

MIT License - Copyright (c) 2026 Hikaproj. See [LICENSE](../../LICENSE) and [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md).
