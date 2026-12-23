# WSL コマンド対応表（Microsoft Learn 照合）

WSL GUI Manager 1.0.0 が、Microsoft Learn の WSL ドキュメントに記載された操作・コマンド・オプション・設定項目をどこで GUI 化しているかの対応表です。

- 照合日: 2026-12-23
- 参照した Microsoft Learn ページ:
  - [WSL の基本的なコマンド](https://learn.microsoft.com/ja-jp/windows/wsl/basic-commands)
  - [WSL のインストール](https://learn.microsoft.com/ja-jp/windows/wsl/install)
  - [WSL での詳細設定の構成（.wslconfig / wsl.conf）](https://learn.microsoft.com/ja-jp/windows/wsl/wsl-config)
  - [WSL ディスク領域を管理する方法](https://learn.microsoft.com/ja-jp/windows/wsl/disk-space)
  - [Linux ディスクを WSL 2 にマウントする](https://learn.microsoft.com/ja-jp/windows/wsl/wsl2-mount-disk)
  - [WSL を使用したネットワーク アプリケーションへのアクセス](https://learn.microsoft.com/ja-jp/windows/wsl/networking)
  - [WSL で使用する Linux ディストリビューションをインポートする](https://learn.microsoft.com/ja-jp/windows/wsl/use-custom-distro)
  - [WSL を使用して Linux GUI アプリを実行する](https://learn.microsoft.com/ja-jp/windows/wsl/tutorials/gui-apps)
  - 補足として実機の `wsl --help` に列挙されるオプション（`--name` / `--from-file` / `--vhd-size` / `--fixed-vhd` / `--distribution-id` / `--shell-type` など）

凡例: 「画面」はアプリのタブ名、「生成コマンド」はコマンドプレビューに表示される `wsl.exe` の引数です。

## 1. wsl.exe のコマンドとオプション

| コマンド / オプション | 出典 | アプリでの操作場所 | 実装メモ |
| --- | --- | --- | --- |
| `wsl --install` | basic-commands, install | 新規作成・インストール | 「基本の --install のみ実行」チェックで引数なしの `wsl --install` を生成 |
| `--install --distribution` / `-d` | basic-commands, install | 新規作成・インストール | ディストリビューション欄。オンライン一覧から選択可 |
| `--install --no-launch` | basic-commands | 新規作成・インストール | チェックボックス |
| `--install --web-download` | basic-commands, install | 新規作成・インストール | チェックボックス |
| `--install --location` | basic-commands | 新規作成・インストール | フォルダー参照ダイアログ付き |
| `--install --inbox` | basic-commands | 新規作成・インストール | チェックボックス |
| `--install --enable-wsl1` | basic-commands | 新規作成・インストール | チェックボックス |
| `--install --no-distribution` | basic-commands | 新規作成・インストール | チェックボックス |
| `--install --name` | wsl --help | 新規作成・インストール | 登録名欄 |
| `--install --from-file` | wsl --help | 新規作成・インストール, テンプレート管理 | `.wsl` / tar の指定。テンプレートの「使用」から自動入力 |
| `--install --version <1\|2>` | wsl --help | 新規作成・インストール | WSL バージョン欄 |
| `--install --vhd-size` | wsl --help | 新規作成・インストール | VHD サイズ欄（形式検証あり） |
| `--install --fixed-vhd` | wsl --help | 新規作成・インストール | チェックボックス |
| `wsl --list --verbose` / `-l -v` | basic-commands | ダッシュボード（表示・更新）, 設定エディタ（対象一覧） | UTF-16LE（BOM あり / なし）/ UTF-8 と日本語ヘッダーを解析 |
| `--list --online` / `-l -o` | basic-commands | 新規作成・インストール（オンライン一覧） | 名前・フレンドリ名を解析、検索付き |
| `--list --all` / `--running` / `--quiet` | basic-commands | コマンドランナー | `wsl_commands::list` で生成可能。UI 一覧は全件＋状態表示で代替 |
| `wsl --set-version <distro> <1\|2>` | basic-commands, install | ダッシュボード「WSL バージョン変更」 | 1 / 2 を入力して実行 |
| `wsl --set-default-version <1\|2>` | basic-commands, install | システム | コンボボックスで 1 / 2 を選択 |
| `wsl --set-default <distro>` / `-s` | basic-commands, install | ダッシュボード「既定に設定」 | 選択行に対して実行 |
| `wsl --distribution` / `-d` | basic-commands, install | CUI を開く, ダッシュボード起動, トレイメニュー | ターミナル / コンソールで起動 |
| `wsl --distribution-id <id>` | wsl --help | CUI を開く（RunOptions 経由） | コア生成関数で対応。ダイアログは名前指定が主 |
| `wsl --user` / `-u` | basic-commands | CUI を開く「ユーザー」 | 空欄なら既定ユーザー |
| `wsl --cd <dir>` | wsl --help | CUI を開く「開始ディレクトリ」 | `~` も指定可能 |
| `wsl --shell-type <type>` | wsl --help | CUI を開く「シェルの種類」 | 既定 / standard / login / nologin / none |
| `wsl --exec` / `-e` | wsl --help | CUI を開く「実行コマンド」 | 入力があると `--exec` を付与し引数を分解 |
| `wsl --system` | wsl --help, disk-space | システム「システム配布のシェル」, CUI を開く（システム配布） | 標準コンソール / 選択ターミナルで起動 |
| `wsl ~` | basic-commands | CUI を開く（開始ディレクトリに `~`） | ホームから開始 |
| `wsl --shutdown` | basic-commands, wsl-config | ダッシュボード「すべて停止」, システム, トレイ「すべて停止」 | 確認ダイアログ（設定で省略可） |
| `wsl --terminate` / `-t` | basic-commands, wsl-config | ダッシュボード「停止」, トレイのディストリ削除メニュー | 選択ディストリを停止 |
| `wsl --export <distro> <file>` | basic-commands | インポート・エクスポート | 保存先ダイアログ、`.tar` |
| `--export --vhd` | basic-commands | インポート・エクスポート | チェックボックス |
| `wsl --import <distro> <loc> <file>` | basic-commands, use-custom-distro | インポート・エクスポート, テンプレートの「使用」 | 名前検証・場所・ファイル参照 |
| `--import --vhd` | basic-commands | インポート・エクスポート, テンプレートの「使用」(.vhdx) | チェックボックス |
| `--import --version <1\|2>` | basic-commands, use-custom-distro | インポート・エクスポート | 任意指定 |
| `wsl --import-in-place <distro> <vhdx>` | basic-commands | インポート・エクスポート, テンプレートの「使用」(.vhdx) | ext4 形式の VHDX 用 |
| `wsl --unregister <distro>` | basic-commands | ダッシュボード「登録解除」 | データ消失の確認ダイアログ付き |
| `wsl --manage <distro> --move <loc>` | disk-space（--manage 節）, wsl --help | ダッシュボード「場所を移動」, インポート・エクスポート「移動」 | 失敗時は Export → Unregister → Import を案内 |
| `wsl --manage <distro> --set-sparse <true\|false>` | disk-space, wsl --help | インポート・エクスポート「スパース設定を適用」 | チェックボックスで真偽を選択 |
| `wsl --manage <distro> --set-default-user <user>` | wsl --help | インポート・エクスポート「既定ユーザーを変更」 | 旧 `<Distro> config --default-user` の代替 |
| `wsl --manage <distro> --resize <size>` | disk-space | インポート・エクスポート「サイズを変更」 | 例: `128GB`。形式検証あり |
| `wsl --mount <DiskPath>` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | パス未入力時は実行不可 |
| `--mount --vhd` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | チェックボックス + `.vhdx` 参照 |
| `--mount --bare` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | チェックボックス |
| `--mount --type` / `-t` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | 編集可能コンボ（ext4 / vfat / exfat / ntfs / btrfs） |
| `--mount --options` / `-o` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | 例: `data=ordered` |
| `--mount --partition` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | 数値検証 |
| `--mount --name` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント | マウントポイント名 |
| `wsl --unmount [DiskPath]` | basic-commands, wsl2-mount-disk | ディスク・VHD マウント「このパスをアンマウント」「すべてアンマウント」 | パス省略で全解除 |
| `wsl --update` | basic-commands, install, gui-apps | システム「WSL を更新」 | 管理者権限が必要な場合あり |
| `--update --web-download` | basic-commands | システム | チェックボックス |
| `--update --pre-release` | install | システム | チェックボックス |
| `wsl --status` | basic-commands | システム「状態を表示」 | 出力をログに表示 |
| `wsl --version` | basic-commands, install | システム「バージョン情報」 | 出力をログに表示 |
| `wsl --help` | basic-commands | システム「ヘルプ表示」 | 出力をログに表示 |
| `wsl --debug-shell` | wsl --help | システム「デバッグ シェル」 | 新しいコンソールで起動 |
| `wsl hostname -I` | basic-commands, networking | システム「ディストリビューションの IP を取得」 | ディストリ選択可（空欄で既定） |
| 任意の `wsl.exe` 引数 | wsl --help | システム「カスタム コマンド ランナー」 | 入力した引数をそのまま `wsl.exe` に渡す |

### 非推奨コマンド

| コマンド | 出典 | 対応 |
| --- | --- | --- |
| `wslconfig.exe` | basic-commands（非推奨） | GUI では扱わない。旧構文の互換のため必要な場合はコマンドランナーから呼び出し可能 |
| `bash`（WSL の旧ランチャー） | basic-commands（非推奨） | 同上 |
| `lxrun` | basic-commands（非推奨） | 同上 |

## 2. `.wslconfig`（全 42 キー）

出典: [WSL での詳細設定の構成](https://learn.microsoft.com/ja-jp/windows/wsl/wsl-config)。設定エディタの「.wslconfig (グローバル)」で全キーをフォーム編集できます。全キーに 8 言語の説明、検証、既定値表示があります。

### `[wsl2]`（33 キー）

| キー | 型 | 既定値 | 備考 |
| --- | --- | --- | --- |
| `kernel` | パス | Microsoft 提供カーネル | カスタム カーネルの絶対 Windows パス |
| `kernelModules` | パス | カスタム カーネル モジュール VHD | 絶対 Windows パス |
| `memory` | サイズ | RAM の 50% | 例: `4GB` |
| `processors` | 整数 | 全プロセッサ | 1 以上 |
| `localhostForwarding` | 真偽値 | `true` | mirrored では無視 |
| `kernelCommandLine` | 文字列 | なし | 追加カーネル引数 |
| `safeMode` | 真偽値 | `false` | Windows 11 のみ |
| `swap` | サイズ | メモリの 25% | `0` で無効 |
| `swapFile` | パス | `%Temp%\swap.vhdx` | 絶対 Windows パス |
| `guiApplications` | 真偽値 | `true` | WSLg（X11 / Wayland） |
| `debugConsole` | 真偽値 | `false` | Windows 11 のみ |
| `maxCrashDumpCount` | 整数 | `10` | 0 以上 |
| `nestedVirtualization` | 真偽値 | `true` | Windows 11 のみ |
| `vmIdleTimeout` | 整数 | `60000` | Windows 11 のみ（ミリ秒） |
| `dnsProxy` | 真偽値 | `true` | NAT モードのみ |
| `networkingMode` | 列挙 | `NAT` | none / nat / bridged / mirrored / consomme（Windows 11） |
| `firewall` | 真偽値 | `true` | Windows 11 |
| `dnsTunneling` | 真偽値 | `true` | Windows 11 |
| `autoProxy` | 真偽値 | `true` | Windows 11 |
| `defaultVhdSize` | サイズ | `1099511627776` (1 TB) | 新規 VHD の最大サイズ |
| `virtiofs` | 真偽値 | `false` | 実験的 |
| `kernelDebugPort` | 整数 | `0` | 0 から 65535、0 で無効 |
| `gpuSupport` | 真偽値 | `true` | GPU サポート |
| `systemDistro` | パス | WSL 付属のシステム配布 | `.img` / `.vhd` |
| `telemetry` | 真偽値 | `true` | 診断テレメトリ |
| `debugConsoleLogFile` | パス | 無効 | カーネル コンソール出力先 |
| `kernelBootTimeout` | 整数 | `30000` | ミリ秒 |
| `distributionStartTimeout` | 整数 | `60000` | ミリ秒 |
| `mountDeviceTimeout` | 整数 | `5000` | ミリ秒 |
| `crashDumpFolder` | パス | `%Temp%\wsl-crashes` | フォルダー |
| `loadDefaultKernelModules` | 真偽値 | `true` | `tun`, `ip_tables`, `br_netfilter` |
| `loadKernelModules` | リスト | なし | カンマ区切りの追加モジュール |
| `isolateDistroCgroup` | 真偽値 | `true` | cgroup v2 が必要 |

### `[general]`（2 キー）

| キー | 型 | 既定値 | 備考 |
| --- | --- | --- | --- |
| `instanceIdleTimeout` | 整数 | `15000` | -1 で自動終了を無効（ミリ秒） |
| `distributionInstallPath` | パス | `%LocalAppData%\wsl` | 新規インストールの既定ディレクトリ |

### `[experimental]`（7 キー）

| キー | 型 | 既定値 | 備考 |
| --- | --- | --- | --- |
| `autoMemoryReclaim` | 列挙 | `dropCache` | disabled / gradual / dropCache |
| `sparseVhd` | 真偽値 | `false` | 新規 VHD を自動でスパース化 |
| `bestEffortDnsParsing` | 真偽値 | `false` | Windows 11 |
| `dnsTunnelingIpAddress` | 文字列 | `10.255.255.254` | Windows 11 |
| `initialAutoProxyTimeout` | 整数 | `1000` | ミリ秒（Windows 11） |
| `ignoredPorts` | リスト | なし | mirrored モード用（Windows 11） |
| `hostAddressLoopback` | 真偽値 | `false` | mirrored モード用（Windows 11） |

## 3. `wsl.conf`（全 19 キー）

出典: 同上。設定エディタの「wsl.conf (ディストリビューション別)」で、対象ディストリビューションの `/etc/wsl.conf` を root で読み書きします（保存前に `/etc/wsl.conf.bak` を作成）。

| セクション | キー | 型 | 既定値 | 備考 |
| --- | --- | --- | --- | --- |
| `[automount]` | `enabled` | 真偽値 | `true` | DrvFs 自動マウント |
| `[automount]` | `mountFsTab` | 真偽値 | `true` | `/etc/fstab` を処理 |
| `[automount]` | `root` | 文字列 | `/mnt/` | マウント先ディレクトリ |
| `[automount]` | `options` | 文字列 | なし | 例: `metadata,uid=1000,gid=1000,umask=022,case=off` |
| `[automount]` | `ldconfig` | 真偽値 | `true` | GPU ライブラリと ldconfig |
| `[automount]` | `cgroups` | 列挙 | `v2` | v1 / v2 |
| `[network]` | `generateHosts` | 真偽値 | `true` | `/etc/hosts` 生成 |
| `[network]` | `generateResolvConf` | 真偽値 | `true` | `/etc/resolv.conf` 生成 |
| `[network]` | `hostname` | 文字列 | Windows ホスト名 | ディストリのホスト名 |
| `[interop]` | `enabled` | 真偽値 | `true` | Windows プロセス起動 |
| `[interop]` | `appendWindowsPath` | 真偽値 | `true` | Windows PATH を追加 |
| `[user]` | `default` | 文字列 | 初回作成ユーザー | 既定ユーザー |
| `[boot]` | `command` | 文字列 | なし | root で実行する起動コマンド |
| `[boot]` | `protectBinfmt` | 真偽値 | `true` | systemd 有効時の保護 |
| `[boot]` | `systemd` | 真偽値 | `false` | systemd を有効化（WSL 2） |
| `[boot]` | `initTimeout` | 整数 | `10000` | ミリ秒 |
| `[gpu]` | `enabled` | 真偽値 | `true` | GPU 準仮想化 |
| `[gpu]` | `appendLibPath` | 真偽値 | `true` | `/usr/lib/wsl/lib` を PATH へ |
| `[time]` | `useWindowsTimezone` | 真偽値 | `true` | Windows のタイムゾーンに同期 |

## 4. Microsoft Learn トピック別のカバレッジ

| Learn ページ | 反映した機能 |
| --- | --- |
| [basic-commands](https://learn.microsoft.com/ja-jp/windows/wsl/basic-commands) | すべての主要コマンドを上表のとおり GUI 化。IP アドレス確認（`hostname -I`）はシステム画面、ディストリ実行とシェル起動はダッシュボード / CUI ダイアログ / トレイ |
| [install](https://learn.microsoft.com/ja-jp/windows/wsl/install) | `wsl --install` の全引数フォーム、オンライン一覧、既定バージョン、ディストリごとのバージョン変更、既定ディストリ設定、`--update --pre-release`。管理者権限が必要な `wsl --install` の出力はログに表示 |
| [wsl-config](https://learn.microsoft.com/ja-jp/windows/wsl/wsl-config) | `.wslconfig` 42 キーと `wsl.conf` 19 キーのフォーム編集、検証、バックアップ、生ファイルプレビュー。`wsl --shutdown` / `--terminate` で変更を反映する手順を案内 |
| [disk-space](https://learn.microsoft.com/ja-jp/windows/wsl/disk-space) | `--manage --resize`、`--set-sparse`、`--move`、VHDX 圧縮ヘルパー（`Optimize-VHD` / `diskpart compact vdisk`）、VHDX パスの自動検出（レジストリの `BasePath` + `ext4.vhdx`）、ディスクサイズ表示。`df -h` や `e2fsck` などの Linux 内コマンドや手動 `diskpart expand vdisk` はカスタム コマンド ランナーから実行可能 |
| [wsl2-mount-disk](https://learn.microsoft.com/ja-jp/windows/wsl/wsl2-mount-disk) | `--mount` の全オプション、`--unmount`（パス指定 / 全解除）、物理ディスク一覧の取得（`Win32_DiskDrive`）、管理者権限の注意表示 |
| [networking](https://learn.microsoft.com/ja-jp/windows/wsl/networking) | `networkingMode`（mirrored / NAT など）、`dnsTunneling`、`autoProxy`、`firewall`、`dnsProxy`、`[experimental]` のネットワーク関連キー、`hostname -I`。`netsh interface portproxy` や Hyper-V ファイアウォール設定などの管理者向け補助コマンドはカスタム コマンド ランナーで実行可能 |
| [systemd](https://learn.microsoft.com/ja-jp/windows/wsl/wsl-config#systemd-support) | `[boot] systemd=true` を設定エディタで編集、`wsl --shutdown` ボタン、`--manage --set-default-user` など |
| [use-custom-distro](https://learn.microsoft.com/ja-jp/windows/wsl/use-custom-distro) | `--import`（tar / VHDX / バージョン指定）、`--import-in-place`、テンプレート管理と「使用」ボタン、`wsl.conf` の `[user] default` 編集 |
| [filesystems](https://learn.microsoft.com/ja-jp/windows/wsl/filesystems) 相当 | ダッシュボードの「エクスプローラー」で `\\wsl.localhost\<Distro>` を開く（失敗時は `\\wsl$\<Distro>` にフォールバック） |
| [tutorials/gui-apps](https://learn.microsoft.com/ja-jp/windows/wsl/tutorials/gui-apps) | `.wslconfig` の `guiApplications` を設定エディタで編集、`wsl --update` と `wsl --shutdown` ボタン |
| [tutorials/gpu-compute](https://learn.microsoft.com/ja-jp/windows/wsl/tutorials/gpu-compute) 相当 | `.wslconfig` の `gpuSupport`、`wsl.conf` の `[gpu] enabled` / `appendLibPath`、`[automount] ldconfig` を設定エディタで編集 |

## 5. GUI では直接扱わない項目と代替手段

| 項目 | 理由 | 代替 |
| --- | --- | --- |
| `wslconfig.exe` / `bash` / `lxrun`（非推奨コマンド） | Microsoft が非推奨と明記 | カスタム コマンド ランナー |
| 手動の `dism.exe` / MSI によるオフライン インストール | 管理者向けの手動手順で、`wsl --install --inbox` / `--web-download` が GUI で利用可能 | 新規作成・インストール画面、またはカスタム コマンド ランナー |
| ネットワーク ファイアウォール規則や portproxy の追加 | `wsl.exe` の操作ではなく管理者権限の Windows コマンド | カスタム コマンド ランナー |
| WSL コンテナー（`wslc.exe`）の設定 | WSL2 ディストリビューション向け `.wslconfig` の対象外と Learn に明記 | 対象外 |
| `wsl --update --rollback` など Learn 本文に未掲載の新しい `wsl.exe` オプション | 公式ドキュメントの照合範囲外 | カスタム コマンド ランナー（例: `--update --rollback`） |

## 6. 検証範囲

Linux 環境でのクロスビルドで、次を確認しています。

- コアのユニットテスト 384 チェック全件通過（コマンド生成・引数クォート・全フラグ、UTF-16LE（BOM あり / なし）/ UTF-8 の出力パース、INI ラウンドトリップと検証、テンプレート ストア、設定永続化、トレイ メニュー構成、`--tray` 引数解析、自動起動コマンド、VHDX 圧縮スクリプト、8 言語 i18n 349 キー x 8 言語 = 2,792 セルの欠落 0・プレースホルダー一致・絵文字 0）
- 絵文字チェック 0 件
- Windows 向けクロスビルド（LLVM-MinGW、静的リンク）で警告・エラー 0、インポート DLL は Windows 標準のみ

Windows 実機では次が未確認です（環境に Windows がなかったため）。

- Win32 UI の実際の描画・レイアウト・DPI スケーリング・フォント表示
- 実際の WSL2 ディストリビューションに対する `wsl.exe` の実行、レジストリからの VHDX パス取得、トレイアイコンの表示と `TaskbarCreated` の動作
- 管理者権限を要するマウント / 更新 / VHDX 圧縮（UAC プロンプト）の動作
- インストーラー（NSIS）の実行と 8 言語 UI の表示、自動起動レジストリの実際の適用
