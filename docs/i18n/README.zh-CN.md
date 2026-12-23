# WSL GUI Manager（简体中文）

用于管理 WSL2 的轻量级原生 Windows 桌面应用，仅使用 C++17 与 Win32 API（不依赖 Electron、WebView2、Qt 或 .NET）。

- 制作方：Hikaproj
- 版本：1.1.2
- 许可证：MIT License
- 语言：日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

## v1.1.0 新功能
- v1.1.2 修复：按钮、复选框与仪表盘列表改用 Windows 标准原生控件并按字体度量布局，修复按钮变黑、文字与数字被裁剪以及图标变形的问题；侧边栏改为简洁的文字导航并使用真实的 app.ico 图标。
- v1.1.1 修复：修复从 v1.0.0 更新时安装程序和卸载程序卡在 0% 的问题。现在只向 v1.1.0 及以上版本发送 `--quit`，所有停止进程的命令都有 4 秒超时，并且每个步骤都会在日志中显示进度。
- Fluent Design UI 全面刷新：带矢量图标的侧边栏、页面标题区、圆角卡片、KPI 摘要卡片与发行版卡片行、动画开关与自定义 Fluent 按钮。
- 浅色 / 深色主题自动跟随 Windows，也可在设置、侧边栏主题按钮与托盘菜单中选择“跟随系统 / 浅色 / 深色”；支持 DWM 深色标题栏、Windows 11 圆角与 Mica 背景请求、系统强调色。
- 可折叠的停靠式命令预览与日志面板（进度条、带颜色的退出代码标签）、细滚动条。
- 安装程序区分全新安装 / 更新（vX.Y.Z -> v1.1.0）/ 重新安装（修复），安全关闭运行中的程序（`--quit` -> `taskkill /T` -> `/F`），保留设置与模板；卸载程序可选择是否删除设置和日志（默认保留）。
- 新增 MSIX 打包资产与脚本；未签名的 .msix 需要先签名（自签名并信任，或 Store 签名）才能安装。
- 新增 `--quit` 命令行参数。设置保存位置改为 `%APPDATA%\WSL-GUI-Manager\settings.ini`（首次启动自动迁移 v1.0.0 的设置）。

## 功能

- **仪表板**：列出已安装的发行版（名称、状态、WSL 版本、默认标记、VHDX 位置、磁盘大小），实时搜索，启动 / 停止（`--terminate`）/ 重启 / 全部停止（`--shutdown`）/ 设为默认（`--set-default`）/ 移动（`--manage --move`）/ 注销（`--unregister`）/ 更改 WSL 版本（`--set-version`）；“打开终端”对话框可指定终端应用、用户（`--user`）、起始目录（`--cd`）、Shell 类型（`--shell-type`）、执行命令（`--exec`）与系统发行版（`--system`）；可在资源管理器中打开 `\\wsl.localhost\<发行版>`。
- **安装**：搜索 `wsl --list --online`，支持 `wsl --install` 的全部选项（`--distribution`、`--name`、`--location`、`--from-file`、`--version`、`--vhd-size`、`--fixed-vhd`、`--web-download`、`--no-launch`、`--no-distribution`、`--enable-wsl1`、`--inbox`，以及未安装 WSL 时使用的基本 `--install`）。命令预览实时更新，可复制或执行。
- **导入 / 导出 / 管理**：`--export`（tar 或 `--vhd`）、`--import`（`--vhd`、`--version`）、`--import-in-place`，以及 `--manage`（`--move`、`--set-sparse`、`--set-default-user`、`--resize`）。提供 VHDX 压缩助手：生成管理员 PowerShell 脚本（优先 `Optimize-VHD -Mode Full`，否则回退到 `diskpart compact vdisk`）。
- **模板管理**：查看、搜索、复制添加或引用注册、删除已下载的模板（`.tar`、`.tar.gz`、`.tgz`、`.tar.xz`、`.txz`、`.tar.zst`、`.wsl`、`.vhdx`）。点击“使用此模板”可自动填入导入或安装页面。
- **磁盘 / VHD 挂载**：`wsl --mount` 全部参数（`--vhd`、`--bare`、`--type`、`--options`、`--partition`、`--name`）、`wsl --unmount`（指定路径或全部卸载）以及物理磁盘列表。
- **配置编辑器**：以表单编辑全部 42 个 `.wslconfig` 键（`[wsl2]`、`[general]`、`[experimental]`）与 19 个 `wsl.conf` 键（`[automount]`、`[network]`、`[interop]`、`[user]`、`[boot]`、`[gpu]`、`[time]`），提供 8 种语言的说明、验证、默认值、Windows 11 提示、原始文件预览，以及保存前的 `.bak` 备份。保留注释和未知键。
- **系统维护**：`wsl --status`、`--version`、`--help`、`--update`（`--pre-release`、`--web-download`）、`--set-default-version`、`--shutdown`、`--system`、`--debug-shell`、`hostname -I`，以及可向 `wsl.exe` 传递任意参数的自定义命令运行器。
- **应用设置与通知区域（系统托盘）**：
  - 即时切换 8 种显示语言。
  - 设置模板文件夹、默认安装位置与终端应用。
  - 使用 `Shell_NotifyIconW` 常驻托盘：关闭 (X) 或最小化时驻留（默认开启，可切换），每个会话最多显示一次简洁的气泡通知。
  - 左键单击 / 双击托盘图标可恢复窗口。
  - 多语言右键菜单：打开窗口、按发行版子菜单（打开终端 / 启动 / 停止 / 在资源管理器中打开）、全部停止、模板管理、设置、完全退出。
  - 托盘图标带状态徽标：有发行版运行时为绿色，全部停止时为灰色。
  - Explorer 重启时通过 `TaskbarCreated` 自动恢复托盘图标。
  - **登录 Windows 时自动启动**：在 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 中写入 `"WSL GUI Manager.exe" --tray`（无需管理员权限），可在设置和安装程序组件中配置。
  - **单实例控制**：命名互斥体 `Local\WSLGuiManager.SingleInstance`；再次启动时恢复已有窗口（使用 `--tray` 启动时静默退出）。
  - Per-Monitor V2 DPI 感知。

## 命令行参数

| 参数 | 说明 |
| --- | --- |
| `--tray` | 启动后仅在通知区域运行 |
| `--minimized` | 以最小化到托盘的状态启动 |
| `--distro <名称>` | 启动时预选发行版 |
| `--version` | 显示版本 |
| `--help` | 显示用法 |

## 图标

`assets/app-icon.svg` 为原创矢量设计（圆角石板色底、蓝图网格、终端提示符 `>_`、代表 WSL2 连接的渐变弧线以及层叠窗口面板）。`scripts/make-icon.py` 以抗锯齿方式渲染 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px 的 `assets/app.ico`（32 位 ARGB，256 px 使用 PNG 压缩），并生成 16 / 20 / 24 / 32 / 48 px 的托盘状态图标 `assets/tray-running.ico` 与 `assets/tray-stopped.ico`。

## 构建与测试

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh`：使用 MinGW-w64 交叉编译。
- `scripts/test-linux.sh`：运行核心单元测试（384 项检查：命令生成与引号处理、UTF-16LE/UTF-8 解析、INI 往返与验证、模板存储、设置、托盘模型与参数解析、8 种语言 349 个键 / 2,792 个单元格的完整性及零表情符号）。
- `python3 scripts/check-emoji.py .`：确认仓库中表情符号为 0。

## 文档

- [WSL 命令对应表](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## 许可证

MIT License - Copyright (c) 2026 Hikaproj。详见 [LICENSE](../../LICENSE) 与 [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)。
