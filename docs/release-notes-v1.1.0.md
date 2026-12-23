# WSL GUI Manager v1.1.0

Win10/11 の Fluent Design に合わせて UI を全面刷新し、インストーラーの新規インストール / 更新 / 修復と安全なアンインストール、MSIX パッケージ資産を追加した大幅アップデートです（C++17 / Win32 API のみ、追加ランタイム不要）。

## ハイライト

### Fluent モダン UI へ全面刷新
- 左ナビゲーション サイドバー（ベクター線画アイコン、アクセントピル、ホバー）＋ ページ ヘッダー（タイトル・サブタイトル・右側の主アクション）
- 角丸カード レイアウト、KPI サマリーカード（登録数 / 稼働中 / 停止中 / 既定 WSL バージョン）
- ダッシュボードのリッチなディストリビューション カード行（状態ドット、既定 / WSL バージョン ピル、VHDX パス・容量、ターミナル / 起動・停止 / フォルダ / 詳細メニュー）
- ライト / ダーク テーマの自動追従（Windows の設定に連動）と手動切替（システム / ライト / ダーク）。設定画面・サイドバー・トレイ メニューから変更可能
- DWM 連携: ダーク タイトルバー、Windows 11 の角丸ウィンドウと Mica 背景リクエスト（非対応環境ではフラット背景へフォールバック）、システム アクセント カラー
- Fluent タイポグラフィ（Segoe UI Variable / Yu Gothic UI など + 等幅 Cascadia Mono / Consolas）と Per-Monitor V2 DPI 対応
- カスタム描画の Fluent ボタン（Primary / Secondary / Subtle / Danger）とトグル スイッチ
- 折りたたみ可能なドック型コマンド プレビュー & 実行ログ パネル（コピー / クリア / 展開・折りたたみ、実行中のプログレス バー、色付き終了コード ピル）
- 長いページは滑らかなスクロールバー付きでスクロール可能

### インストーラー / アンインストーラー
- 既存の DisplayVersion を読み取り、新規インストール / vX.Y.Z からの更新 / 同バージョンの再インストール（修復）を確認画面で分かりやすく表示（8 言語）
- 実行中の WSL GUI Manager（トレイ常駐を含む）を `--quit` → `taskkill /T` → `/F` の順で安全に終了してからファイルを更新
- `%APPDATA%\WSL-GUI-Manager` の設定とダウンロード済みテンプレートを保持
- アンインストーラーは `QuietUninstallString`、実測 `EstimatedSize`、`Publisher=Hikaproj`、`DisplayIcon`、`InstallLocation`、`DisplayVersion` を登録し、設定とログを削除するか残すかを選択可能（既定は保持、テンプレートは常に保持）
- 新 CLI 引数 `--quit`（実行中のインスタンスを安全に終了）

### MSIX
- `packaging/msix/AppxManifest.xml`（Publisher `CN=Hikaproj`、Version `1.1.0.0`、`runFullTrust`、8 言語リソース）とロゴ資産一式（StoreLogo / Square44x44 / Square150x150 / Wide310x150 / Square310x310 / SplashScreen）
- `scripts/build-msix.ps1`: Windows SDK の `makeappx.exe` で MSIX を生成（任意で `signtool.exe` による自己署名とローカル信頼導入）
- `scripts/check-msix-assets.py`: マニフェストとロゴ画像のサイズ・言語・バージョンを検証
- GitHub Actions (Windows) で MSVC ビルド・ユニットテスト・絵文字チェック・MSIX 生成・成果物アップロードを実行
- 注意: 未署名の `.msix` はダブルクリックでは導入できません。自己署名証明書の信頼導入（`build-msix.ps1 -Sign -Trust`）または Store 署名が必要です

### その他
- 設定ファイルの保存先を `%APPDATA%\WSL-GUI-Manager\settings.ini` に変更（v1.0.0 の `%APPDATA%\WSLGuiManager\app_settings.ini` は初回起動時に自動で引き継ぎ）
- 新規翻訳キー 31 件を 8 言語すべてに追加（合計 380 キー）
- 新規ユニットテスト: テーマ判定、レイアウト座標（DPI 100 / 125 / 150 / 200 % で重なり・はみ出しなし）、UI 参照キー静的照合、`--quit`、テーマ設定の永続化

## ダウンロード
- `WSL-GUI-Manager-Setup-1.1.0.exe`: インストーラー（新規 / 更新 / 修復、アンインストーラー付き）
- `WSL-GUI-Manager-Portable-1.1.0.zip`: ポータブル版
- `WSL-GUI-Manager-Source-1.1.0.zip`: ソース一式
- `.msix`: Windows CI（Actions の artifact `WSL-GUI-Manager-msix-unsigned`）または `scripts/build-msix.ps1` で生成できます。未署名のためそのままでは導入できず、自己署名証明書または Store 署名が必要です

## 動作環境
- Windows 10 バージョン 2004 (ビルド 19041) 以降 / Windows 11 (x64)、WSL2
