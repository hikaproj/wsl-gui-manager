# WSL GUI Manager

WSL2 を管理するための軽量ネイティブ Windows デスクトップアプリです（C++17 / Win32 API のみ、Electron・WebView2・Qt・.NET 依存なし）。

- 制作元: Hikaproj
- バージョン: 1.1.2
- ライセンス: MIT License
- 言語: 日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

他の言語の README: [English](docs/i18n/README.en.md) / [简体中文](docs/i18n/README.zh-CN.md) / [繁體中文](docs/i18n/README.zh-TW.md) / [한국어](docs/i18n/README.ko.md) / [Español](docs/i18n/README.es.md) / [Français](docs/i18n/README.fr.md) / [Deutsch](docs/i18n/README.de.md)

## v1.1.2 の修正（Windows 標準コントロール化と表示崩れの根治）
- ボタン・チェックボックスを Windows 標準のネイティブ コントロール（ComCtl v6 ビジュアル スタイルの `BUTTON`）に変更し、自前の GDI+ 描画を廃止しました。Windows 11 既定のホバー・フォーカス・押下・チェック表示になり、未初期化ビットマップによる真っ黒ボタンが起きなくなります
- ダッシュボードのディストリビューション一覧を標準の `ListView`（レポート表示、Explorer テーマ）＋標準アクション ボタン列に変更し、カラムは 名前 / 状態 / WSL / 既定 / VHDX の場所 / ディスクサイズ の 6 列
- 全ページの行高・ラベル幅・ボタン幅・KPI カード高さを GDI の実測フォント メトリクス（`GetTextMetrics` / `DrawText`）から計算し、高 DPI や長い翻訳でも数字・文字が切れないようにしました
- 左サイドバーの手描きベクター アイコンを廃止し、テキストのみのクリーンなナビゲーションに変更。アプリ アイコンは `assets/app.ico` を `LoadImageW` で読み込んだ本物の `HICON` を使用
- オフスクリーン描画はすべて最初に `FillRect` で背景を塗りつぶしてから描画します（未初期化の黒いビットマップを残さない）
- ライト / ダーク テーマの自動追従と手動切替は維持し、ダーク時は `DarkMode_Explorer` / `DarkMode_CFD` と `WM_CTLCOLOR*` で文字と背景のコントラストを確保。Mica は非透明な標準コントロールと相性問題を避けるため使わず、フラット背景 + Windows 11 の角丸ウィンドウにしています

## v1.1.1 の修正（インストーラー ハング修正）
- インストーラー / アンインストーラーが進捗 0% のまま固まる問題を修正しました。旧版（v1.0.0）に `--quit` を送っていたのを v1.1.0 以降のみ・4 秒タイムアウト付きに変更し、プロセス確認・終了 (`tasklist` / `taskkill`) もすべてタイムアウト付きにしました
- インストール / アンインストールの各ステップ（プロセス停止・ファイル配置・ショートカット作成・アンインストーラー作成・サイズ計算・レジストリ登録・完了）をログに表示し、プログレスバーとログが確実に進むようにしました

## v1.1.0 の新機能
- **Fluent モダン UI**: 左サイドバー（ベクター線画アイコン・アクセントピル・ホバー）＋ ページ ヘッダー ＋ 角丸カード レイアウトに全面刷新。ダッシュボードは KPI サマリーカード（登録数 / 稼働中 / 停止中 / 既定 WSL バージョン）とリッチなディストリビューション カード行（状態ドット・既定 / WSL バージョン ピル・VHDX パスと容量・ターミナル / 起動・停止 / フォルダ / 詳細メニュー）
- **テーマ**: ライト / ダークの自動追従（Windows の設定）＋ 設定画面・サイドバー・トレイ メニューから「システム / ライト / ダーク」を手動切替。DWM によるダーク タイトルバー、Windows 11 の角丸ウィンドウと Mica 背景リクエスト（非対応環境はフラット背景へフォールバック）、システム アクセント カラー対応
- **Fluent コントロール**: カスタム描画のボタン（Primary / Secondary / Subtle / Danger）、トグル スイッチ、折りたたみ可能なドック型コマンド プレビュー & 実行ログ パネル（コピー / クリア / 展開・折りたたみ、実行中プログレス バー、色付き終了コード ピル）、スクロールバー付きページ
- **インストーラー刷新**: 新規インストール / 更新（vX.Y.Z → v1.1.0）/ 再インストール（修復）を確認画面で表示。実行中の WSL GUI Manager（トレイ常駐含む）を安全に終了してから更新し、設定・テンプレートを保持。アンインストーラーは `QuietUninstallString`・実測 `EstimatedSize`・設定とログを削除するかの任意選択（既定は保持）に対応
- **MSIX 資産**: `packaging/msix/AppxManifest.xml` とロゴ一式、`scripts/build-msix.ps1`（`makeappx.exe` 生成＋任意で自己署名）を追加。Windows の GitHub Actions で `.msix` を生成できます（未署名の `.msix` はダウンロード後に自己署名証明書の信頼導入または Store 署名が必要）
- **CLI**: `--quit` で実行中のインスタンスを安全に終了
- 設定ファイルの保存先は `%APPDATA%\WSL-GUI-Manager\settings.ini` に変更（v1.0.0 の `%APPDATA%\WSLGuiManager\app_settings.ini` は初回起動時に自動で引き継ぎ）

## 主な機能

### 1. ダッシュボード
- インストール済みディストリビューションの一覧（名前・状態・WSL バージョン・既定・VHDX の場所・ディスクサイズ）
- リアルタイム検索
- 起動 / 停止 (`--terminate`) / 再起動 / すべて停止 (`--shutdown`) / 既定に設定 (`--set-default`)
- 場所の移動 (`--manage --move`)
- 登録解除 (`--unregister`、確認ダイアログ付き)
- WSL バージョン変更 (`--set-version`)
- **CUI を開く** ダイアログ: ターミナル（Windows Terminal / PowerShell 7 / Windows PowerShell / コマンド プロンプト / 標準コンソール）、ユーザー (`--user`)、開始ディレクトリ (`--cd`)、シェルの種類 (`--shell-type`)、実行コマンド (`--exec`)、システム配布 (`--system`) を指定して起動
- エクスプローラーで `\\wsl.localhost\<Distro>` を開く

### 2. 新規作成・インストール
- オンライン一覧 (`wsl --list --online`) の検索と更新
- `wsl --install` の全引数フォーム: `--distribution` / `--name` / `--location` / `--from-file` / `--version` / `--vhd-size` / `--fixed-vhd` / `--web-download` / `--no-launch` / `--no-distribution` / `--enable-wsl1` / `--inbox`、および WSL 未導入環境向けの基本 `--install`
- 入力に合わせて生成コマンドをリアルタイムプレビューし、コピーまたは実行

### 3. インポート・エクスポート・管理
- エクスポート (`--export`、tar / `--vhd`)
- インポート (`--import`、`--vhd` / `--version`)
- 既存 VHDX の登録 (`--import-in-place`)
- 管理操作 (`--manage`): 移動 (`--move`)、スパース VHD (`--set-sparse true|false`)、既定ユーザー (`--set-default-user`)、VHDX サイズ変更 (`--resize`)
- VHDX 圧縮ヘルパー: 管理者権限の PowerShell スクリプトを生成し UAC 昇格で実行（`Optimize-VHD -Mode Full`、Hyper-V モジュールがない環境では `diskpart compact vdisk` にフォールバック）
- 古い WSL で移動に失敗した場合の「エクスポート → 登録解除 → インポート」手順を案内

### 4. テンプレート管理
- ダウンロード済みテンプレート（`.tar` / `.tar.gz` / `.tgz` / `.tar.xz` / `.txz` / `.tar.zst` / `.wsl` / `.vhdx`）の一覧・検索・サイズ・更新日時
- ファイルのコピー追加、外部ファイルの参照登録（`refs.ini`）、削除（参照は一覧から外すだけ）
- 「このテンプレートを使用」で種類に応じてインポート画面（tar / `.wsl` はインストール画面、`.vhdx` は VHDX 登録画面）へ自動入力

### 5. ディスク・VHD マウント
- `wsl --mount` の全引数（ディスク / VHD パス、`--vhd`、`--bare`、`--type`、`--options`、`--partition`、`--name`）
- `wsl --unmount`（パス指定 / すべて解除）
- 物理ディスク一覧の取得（PowerShell の `Win32_DiskDrive`）

### 6. 設定エディタ（`.wslconfig` / `/etc/wsl.conf`）
- `.wslconfig` の 42 キー（`[wsl2]` / `[general]` / `[experimental]`）と `wsl.conf` の 19 キー（`[automount]` / `[network]` / `[interop]` / `[user]` / `[boot]` / `[gpu]` / `[time]`）を 8 言語の説明付きフォームで編集
- 型・範囲・選択肢の検証、既定値と Windows 11 限定の表示
- コメント・未知のキー・未知のセクションを保持する INI パーサー、生ファイルプレビュー
- 保存前に `.wslconfig.bak`（または `/etc/wsl.conf.bak`）を作成

### 7. システム・メンテナンス・コマンドランナー
- `wsl --status` / `wsl --version` / `wsl --help`
- `wsl --update`（`--pre-release` / `--web-download`）
- 既定の WSL バージョン設定 (`--set-default-version`)
- `wsl --shutdown`、システム配布のシェル (`--system`)、デバッグ シェル (`--debug-shell`)
- ディストリビューションの IP 取得 (`hostname -I`)
- 任意の引数を `wsl.exe` に渡すカスタム コマンドランナー

### 8. アプリ設定と通知領域（トレイ）
- 表示言語（8 言語）を即時切替、テーマ（システムに従う / ライト / ダーク）
- テーマは設定画面のほか、サイドバー下部のテーマ ボタンとトレイの右クリック メニューからも切替可能
- テンプレート保存先、既定のインストール先、ターミナル アプリの選択
- **通知領域（システムトレイ）常駐**: `Shell_NotifyIconW` を使用
  - 閉じる (X) または最小化でトレイに常駐（設定で切替可能、既定 ON）
  - 最小化時に簡潔なバルーン通知（1 セッション 1 回、設定で切替可能）
  - トレイアイコンの左クリック / ダブルクリックでウィンドウを復元
  - 右クリックのネイティブ メニュー（8 言語）: ウィンドウを開く / ディストリビューションごとのサブメニュー（ターミナルを開く・起動・停止・エクスプローラーで開く）/ すべて停止 / テンプレート管理 / 設定 / 完全に終了
  - 稼働中ディストリビューションの有無でトレイアイコンの状態バッジが変化（緑 = 稼働中あり、グレー = 全停止）
  - Explorer 再起動時は `TaskbarCreated` メッセージでトレイアイコンを自動復元
- **Windows ログオン時の自動起動**: `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` に `"WSL GUI Manager.exe" --tray` を登録（管理者権限不要）。設定画面とインストーラーのコンポーネントから設定可能
- **単一インスタンス制御**: 名前付きミューテックス (`Local\WSLGuiManager.SingleInstance`)。2 重起動時は既存ウィンドウを前面に復元（`--tray` 起動なら静かに終了）
- **DPI 対応**: Per-Monitor V2 マニフェスト、DPI 変更時のフォント・レイアウト再計算

## コマンドライン引数

| 引数 | 説明 |
| --- | --- |
| `--tray` | ウィンドウを表示せず通知領域に常駐して起動 |
| `--minimized` | 最小化状態（トレイ常駐）で起動 |
| `--distro <name>` | 起動時に指定ディストリビューションを選択 |
| `--version` | バージョンを表示 |
| `--help` | 使い方を表示 |

## アイコン

`assets/app-icon.svg` がオリジナルのベクター デザインです（角丸スレート タイル、ブループリント グリッド、ターミナル プロンプト `>_`、WSL2 の接続を表すアクセント グラデーションの弧、レイヤーを表すウィンドウ ペイン）。`scripts/make-icon.py` が 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px をアンチエイリアス付きで描画し、以下を生成します。

- `assets/app.ico`（32-bit ARGB、256 px は PNG 圧縮）: タスクバー、ウィンドウ タイトル、インストーラー (`MUI_ICON` / `MUI_UNICON`)
- `assets/tray-running.ico` / `assets/tray-stopped.ico`: トレイ用の状態バッジ付き（16 / 20 / 24 / 32 / 48 px）
- `assets/icon-256.png` / `assets/icon-preview.png`: プレビュー

## 軽量性

- 純 C++17 + Win32 API + Common Controls v6。追加のランタイム DLL は不要（静的リンク）
- 配布 EXE は約 2.3 MB、インポート DLL は Windows 標準のもの（KERNEL32 / USER32 / GDI32 / COMCTL32 / SHELL32 / ADVAPI32 / comdlg32 / ole32 / UxTheme と UCRT）のみ（GDI+ は不要になりました）
- 待機時はトレイ常駐でもウィンドウ非表示時のみ 20 秒ごとに `wsl --list --verbose` を 1 回実行するだけ

## ダウンロードとインストール

GitHub Releases から取得できます。

- `WSL-GUI-Manager-Setup-1.1.2.exe`: インストーラー（8 言語 UI、MIT ライセンス表示、アンインストーラー付き、`%LOCALAPPDATA%\Programs\WSL GUI Manager` にインストール）
- `WSL-GUI-Manager-Portable-1.1.2.zip`: ポータブル版（EXE + LICENSE + THIRD-PARTY-NOTICES + README）
- `WSL-GUI-Manager-Source-1.1.2.zip`: ソース一式

要件: Windows 10 バージョン 2004 (ビルド 19041) 以降または Windows 11（x64）、WSL2。

## Code signing policy

Free code signing provided by SignPath.io, certificate by SignPath Foundation

- 本プロジェクトは OSS 向け無料コード署名（SignPath Foundation）への申請を準備中です。承認前の公開ビルドは未署名で、承認後に公式リリースのインストーラー / 実行ファイルが SignPath.io 経由で署名されます。
- Committers, reviewers, and approvers: [@hikaproj](https://github.com/hikaproj) (https://github.com/hikaproj)
- Privacy policy: This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.
- 詳細: [docs/code-signing-policy.md](docs/code-signing-policy.md)

## ビルド

### Windows（MSVC または MinGW-w64 / CMake）

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### MinGW-w64 クロスビルド（Linux から）

```bash
scripts/build-windows.sh build/windows
```

### ユニットテスト（Linux / Windows）

```bash
scripts/test-linux.sh build/tests
```

## テストと検証

- ユニットテスト 10,826 チェック: コマンド生成と引数クォート（日本語パス・空白・特殊文字・全フラグ）、`wsl --list --verbose` / `--online` / `--status` / `--version` の UTF-16LE（BOM あり / なし）/ UTF-8 パース、`.wslconfig` / `wsl.conf` ラウンドトリップと検証、テンプレート ストア（追加・参照・検索・重複防止・削除・ストア外削除拒否）、設定永続化、トレイ メニュー構成・`--tray` 引数解析・自動起動コマンド・VHDX 圧縮スクリプト生成、8 言語 i18n（380 キー x 8 言語 = 3,040 セルの欠落 0・プレースホルダー一致・絵文字 0）、レイアウト幾何（100 / 125 / 150 / 200 % DPI）、オフスクリーン描画の塗りつぶし・GDI+ 不使用のソース監査
- 絵文字チェック: `python3 scripts/check-emoji.py .` が 0 件
- クロスビルド: 警告・エラー 0、静的リンク

## ドキュメント

- [WSL コマンド対応表](docs/wsl-command-coverage.md): Microsoft Learn の WSL ドキュメントに記載されたコマンド・オプション・設定項目との対応
- [他の言語の README](docs/i18n/README.en.md): English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch
- [CHANGELOG](CHANGELOG.md)
- [Code signing policy](docs/code-signing-policy.md): コード署名ポリシーとプライバシー方針

## ライセンス

MIT License - Copyright (c) 2026 Hikaproj. 詳細は [LICENSE](LICENSE) を参照してください。サードパーティの通知は [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) を参照してください。
