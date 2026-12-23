# WSL GUI Manager（繁體中文）

用於管理 WSL2 的輕量級原生 Windows 桌面程式，僅使用 C++17 與 Win32 API（不依賴 Electron、WebView2、Qt 或 .NET）。

- 製作：Hikaproj
- 版本：1.1.2
- 授權：MIT License
- 語言：日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

## v1.1.0 新功能
- v1.1.2 修正：按鈕、核取方塊與儀表板清單改用 Windows 標準原生控制項並依字型度量配置，修正按鈕變黑、文字與數字被裁切及圖示變形的問題；側邊欄改為簡潔的文字導覽並使用真正的 app.ico 圖示。
- v1.1.1 修正：修正從 v1.0.0 更新時安裝程式與解除安裝程式卡在 0% 的問題。現在只向 v1.1.0 以上版本送出 `--quit`，所有停止處理程序的命令都有 4 秒逾時，且每個步驟都會在記錄中顯示進度。
- Fluent Design UI 全面刷新：含向量圖示的側邊欄、頁面標題區、圓角卡片、KPI 摘要卡片與發行版卡片列、動畫開關與自訂 Fluent 按鈕。
- 淺色 / 深色主題自動跟隨 Windows，也可在設定、側邊欄主題按鈕與系統匣選單中選擇「跟隨系統 / 淺色 / 深色」；支援 DWM 深色標題列、Windows 11 圓角與 Mica 背景要求、系統強調色。
- 可摺疊的停靠式命令預覽與記錄面板（進度列、有顏色的結束代碼標籤）、細捲軸。
- 安裝程式區分全新安裝 / 更新（vX.Y.Z -> v1.1.0）/ 重新安裝（修復），安全結束執行中的程式（`--quit` -> `taskkill /T` -> `/F`），保留設定與範本；解除安裝程式可選擇是否刪除設定與記錄（預設保留）。
- 新增 MSIX 封裝資產與指令碼；未簽署的 .msix 需先簽署（自我簽署並信任，或 Store 簽署）才能安裝。
- 新增 `--quit` 命令列參數。設定儲存位置改為 `%APPDATA%\WSL-GUI-Manager\settings.ini`（首次啟動自動匯入 v1.0.0 的設定）。

## 功能

- **儀表板**：列出已安裝的發行版（名稱、狀態、WSL 版本、預設標記、VHDX 位置、磁碟大小），即時搜尋，啟動 / 停止（`--terminate`）/ 重新啟動 / 全部停止（`--shutdown`）/ 設為預設（`--set-default`）/ 移動（`--manage --move`）/ 移除註冊（`--unregister`）/ 變更 WSL 版本（`--set-version`）；「開啟終端機」對話方塊可指定終端機應用程式、使用者（`--user`）、起始目錄（`--cd`）、Shell 類型（`--shell-type`）、執行命令（`--exec`）與系統發行版（`--system`）；可在檔案總管開啟 `\\wsl.localhost\<發行版>`。
- **安裝**：搜尋 `wsl --list --online`，支援 `wsl --install` 全部選項（`--distribution`、`--name`、`--location`、`--from-file`、`--version`、`--vhd-size`、`--fixed-vhd`、`--web-download`、`--no-launch`、`--no-distribution`、`--enable-wsl1`、`--inbox`，以及尚未安裝 WSL 時使用的基本 `--install`）。命令預覽即時更新，可複製或執行。
- **匯入 / 匯出 / 管理**：`--export`（tar 或 `--vhd`）、`--import`（`--vhd`、`--version`）、`--import-in-place`，以及 `--manage`（`--move`、`--set-sparse`、`--set-default-user`、`--resize`）。內含 VHDX 壓縮助手：產生系統管理員 PowerShell 指令碼（優先 `Optimize-VHD -Mode Full`，否則改用 `diskpart compact vdisk`）。
- **範本管理**：檢視、搜尋、複製新增或參照註冊、刪除已下載的範本（`.tar`、`.tar.gz`、`.tgz`、`.tar.xz`、`.txz`、`.tar.zst`、`.wsl`、`.vhdx`）。按一下「使用此範本」即可自動填入匯入或安裝頁面。
- **磁碟 / VHD 掛載**：`wsl --mount` 全部參數（`--vhd`、`--bare`、`--type`、`--options`、`--partition`、`--name`）、`wsl --unmount`（指定路徑或全部卸載）以及實體磁碟清單。
- **設定編輯器**：以表單編輯全部 42 個 `.wslconfig` 機碼（`[wsl2]`、`[general]`、`[experimental]`）與 19 個 `wsl.conf` 機碼（`[automount]`、`[network]`、`[interop]`、`[user]`、`[boot]`、`[gpu]`、`[time]`），提供 8 種語言的說明、驗證、預設值、Windows 11 提示、原始檔案預覽，以及儲存前的 `.bak` 備份。保留註解與未知機碼。
- **系統維護**：`wsl --status`、`--version`、`--help`、`--update`（`--pre-release`、`--web-download`）、`--set-default-version`、`--shutdown`、`--system`、`--debug-shell`、`hostname -I`，以及可傳遞任意參數給 `wsl.exe` 的自訂命令執行器。
- **應用程式設定與通知區域（系統匣）**：
  - 即時切換 8 種顯示語言。
  - 設定範本資料夾、預設安裝位置與終端機應用程式。
  - 使用 `Shell_NotifyIconW` 常駐系統匣：關閉 (X) 或最小化時駐留（預設開啟，可切換），每次工作階段最多顯示一次簡潔的氣球通知。
  - 左鍵單擊 / 雙擊系統匣圖示可還原視窗。
  - 多語言右鍵功能表：開啟視窗、依發行版的子功能表（開啟終端機 / 啟動 / 停止 / 在檔案總管中開啟）、全部停止、範本管理、設定、完全結束。
  - 系統匣圖示含狀態徽章：有發行版執行中為綠色，全部停止為灰色。
  - Explorer 重新啟動時透過 `TaskbarCreated` 自動還原系統匣圖示。
  - **登入 Windows 時自動啟動**：在 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 寫入 `"WSL GUI Manager.exe" --tray`（不需系統管理員權限），可在設定與安裝程式元件中設定。
  - **單一執行個體控制**：具名互斥鎖 `Local\WSLGuiManager.SingleInstance`；再次啟動時還原既有視窗（使用 `--tray` 啟動時靜默結束）。
  - Per-Monitor V2 DPI 感知。

## 命令列參數

| 參數 | 說明 |
| --- | --- |
| `--tray` | 啟動後僅在通知區域執行 |
| `--minimized` | 以最小化到系統匣的狀態啟動 |
| `--distro <名稱>` | 啟動時預選發行版 |
| `--version` | 顯示版本 |
| `--help` | 顯示用法 |

## 圖示

`assets/app-icon.svg` 為原創向量設計（圓角石板色底、藍圖網格、終端提示符 `>_`、代表 WSL2 連線的漸層弧線以及層疊視窗面板）。`scripts/make-icon.py` 以反鋸齒方式算繪 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px 的 `assets/app.ico`（32 位元 ARGB，256 px 使用 PNG 壓縮），並產生 16 / 20 / 24 / 32 / 48 px 的系統匣狀態圖示 `assets/tray-running.ico` 與 `assets/tray-stopped.ico`。

## 建置與測試

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh`：使用 MinGW-w64 交叉編譯。
- `scripts/test-linux.sh`：執行核心單元測試（384 項檢查：命令產生與引號處理、UTF-16LE/UTF-8 解析、INI 往返與驗證、範本儲存、設定、系統匣模型與參數解析、8 種語言 349 個機碼 / 2,792 個儲存格的完整性及零表情符號）。
- `python3 scripts/check-emoji.py .`：確認儲存庫中表情符號為 0。

## 文件

- [WSL 命令對應表](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## 授權

MIT License - Copyright (c) 2026 Hikaproj。詳見 [LICENSE](../../LICENSE) 與 [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)。
