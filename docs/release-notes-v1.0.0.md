# WSL GUI Manager v1.0.0

WSL2 を管理する軽量ネイティブ Windows デスクトップアプリの初回リリースです（C++17 / Win32 API のみ、追加ランタイム不要）。

## 主な内容

- ダッシュボード: インストール済みディストリビューションの表示・検索・起動・停止・再起動・すべて停止・既定設定・移動・登録解除・WSL バージョン変更・CUI 起動ダイアログ・エクスプローラー連携
- 新規作成・インストール: オンライン一覧の検索と `wsl --install` の全引数（`--distribution` / `--name` / `--location` / `--from-file` / `--version` / `--vhd-size` / `--fixed-vhd` / `--web-download` / `--no-launch` / `--no-distribution` / `--enable-wsl1` / `--inbox` / 基本 `--install`）、ライブ コマンドプレビュー
- インポート・エクスポート・管理: `--export`（tar / `--vhd`）、`--import`（`--vhd` / `--version`）、`--import-in-place`、`--manage`（`--move` / `--set-sparse` / `--set-default-user` / `--resize`）、VHDX 圧縮ヘルパー（UAC 昇格、`Optimize-VHD` と `diskpart` フォールバック）
- テンプレート管理: `.tar` / `.tar.gz` / `.tar.xz` / `.wsl` / `.vhdx` などの一覧・検索・コピー追加・参照登録・削除・ワンクリックでインポート / インストールへ入力
- ディスク・VHD マウント: `wsl --mount` 全引数、`--unmount`、物理ディスク一覧
- 設定エディタ: `.wslconfig` 42 キーと `wsl.conf` 19 キーを 8 言語説明付きで編集、検証、生ファイルプレビュー、`.bak` バックアップ
- システム・メンテナンス: `--status` / `--version` / `--help` / `--update` / `--set-default-version` / `--shutdown` / `--system` / `--debug-shell` / `hostname -I` / カスタム コマンドランナー
- アプリ設定: 8 言語（日本語・English・简体中文・繁體中文・한국어・Español・Français・Deutsch）の即時切替、テンプレートフォルダー、既定インストール先、ターミナル選択
- 通知領域（トレイ）常駐: `Shell_NotifyIconW`、閉じる / 最小化で常駐（既定 ON・切替可）、バルーン通知（1 セッション 1 回）、左クリックで復元、多言語右クリックメニュー（ウィンドウを開く・ディストリ別サブメニュー・すべて停止・テンプレート・設定・完全に終了）、稼働状態バッジ付きトレイアイコン、Explorer 再起動時の自動復元（`TaskbarCreated`）
- Windows ログオン時の自動起動（`HKCU\...\Run` に `--tray`、管理者権限不要）を設定画面とインストーラー コンポーネントに用意
- 単一インスタンス制御（名前付きミューテックス）と `--tray` / `--minimized` / `--distro` / `--version` / `--help` 引数
- Per-Monitor V2 DPI 対応
- オリジナル ベクター アイコン（`assets/app-icon.svg`）から 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px の `app.ico`（256 px は PNG 圧縮、32-bit ARGB）とトレイ状態アイコン（稼働中 / 全停止）を生成し、タスクバー・ウィンドウ・トレイ・インストーラーに適用
- NSIS インストーラー（8 言語 UI、MIT ライセンス表示、アンインストーラー、自動起動コンポーネント）
- ポータブル ZIP とソース ZIP

## 検証

- コア ユニットテスト 384 チェック全件通過
- 8 言語 i18n: 349 キー x 8 言語 = 2,792 セル、欠落 0、プレースホルダー一致、絵文字 0
- 絵文字チェック スクリプト: 0 件
- Windows 向けクロスビルド: 警告・エラー 0、静的リンク、Windows 標準 DLL のみに依存
- NSIS インストーラー: `-WX`（警告をエラー扱い）で成功

## 既知の未確認範囲

Linux 環境でのクロスビルドのため、Windows 実機での Win32 UI 描画・DPI スケーリング、実 WSL2 ディストリビューション操作、管理者権限を要するマウント / 更新 / VHDX 圧縮、インストーラーの実行は未確認です。

## ダウンロード

- `WSL-GUI-Manager-Setup-1.0.0.exe`（インストーラー）
- `WSL-GUI-Manager-Portable-1.0.0.zip`（ポータブル）
- `WSL-GUI-Manager-Source-1.0.0.zip`（ソース）

ライセンス: MIT License - Copyright (c) 2026 Hikaproj
