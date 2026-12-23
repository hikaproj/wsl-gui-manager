# WSL GUI Manager v1.1.2

Windows 実機で発生していた UI の表示崩れ（真っ黒なボタン・文字や数字の見切れ・アイコン崩れ）を根治し、ボタン・チェックボックス・一覧を Windows 10/11 標準のネイティブ コントロール中心のクリーンな UI に切り替えた修正版です。既存の全 WSL2 機能、8 言語 UI、トレイ常駐、アプリアイコン、v1.1.1 の安全なインストーラー / アンインストーラー、Code signing policy はそのまま維持しています。

## 修正内容

### 1. 真っ黒なボタンの修正
- 原因: カスタム描画の `FluentButton` / `FluentToggle` が `CreateCompatibleBitmap` で作った未初期化のビットマップ（初期値は RGB(0,0,0)）に、背景色で塗りつぶさずに半透明・角丸の描画を行っていたため、非ホバー時や角丸の外側が真っ黒になっていました。
- 修正: 自前の GDI+ ボタン / トグルの描画を廃止し、**Windows 標準 `WC_BUTTONW`** に切り替えました。通常ボタンは `BS_PUSHBUTTON`、主操作は `BS_DEFPUSHBUTTON`、チェックボックスは `BS_AUTOCHECKBOX | BS_MULTILINE` で、ライト時は `Explorer` テーマ、ダーク時は `DarkMode_Explorer` を適用します。ホバー・フォーカス・押下・チェック状態は Windows 11 既定の見た目になります。
- 全オフスクリーン描画（メイン フレーム、ページ ホスト）は `CreateCompatibleBitmap` の直後に必ず `FillRect` で背景を塗りつぶしてから描画するようにしました（未塗りの黒いビットマップを残す箇所は 0 件）。

### 2. 数字・文字の見切れ修正
- 原因: KPI カード・ピルバッジ・ラベル・ボタンが固定高さ・固定幅で、`Yu Gothic UI` / ClearType の実測フォント高さより小さい枠に収めていたため、上下左右が切れていました。
- 修正: 行高・ラベル高さ・ボタン高さ・チェックボックスの折り返し高さ・KPI カード高さ・ヘッダー / ドック高さを、すべて `GetTextMetricsW`（`tmHeight + tmExternalLeading`）と `DrawTextW(DT_CALCRECT)` の実測値から計算するようにしました。
- ラベル列幅・ボタン幅・コンボボックス幅も実際の翻訳文字列から実測し、ドイツ語などの長い翻訳でも切れないようにしました。チェックボックスは `BS_MULTILINE` で複数行に折り返し、必要な高さを自動確保します。
- Windows のシステム メッセージ フォント（`SPI_GETNONCLIENTMETRICS` の `lfMessageFont`）を基準にフォント セットを生成し、標準コントロールとラベルの文字サイズ・メトリクスが一致するようにしました。

### 3. アイコン崩れの修正
- 原因: 左サイドバーのアイコンを `GDI+` の手描きベクター パスで描画していたため、小サイズ・実機スケーリングで歪んでいました。
- 修正: 手描きベクター アイコンを廃止し、サイドバーはテキストのみのクリーンなナビゲーションにしました。アプリ アイコンは `assets/app.ico` を `LoadImageW` で読み込んだ本物の `HICON` を `DrawIconEx` で描画します（トレイ アイコンも従来どおり本物の `.ico` リソース）。

### 4. ダッシュボードの標準 ListView 化
- 複雑なカスタム カード行をやめ、Windows 標準の `WC_LISTVIEWW`（レポート表示、`Explorer` テーマ、`LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER`）＋標準アクション ボタン列に変更しました。
- カラムは 名前 / 状態 / WSL / 既定 / VHDX の場所 / ディスクサイズ の 6 列で、見出し幅は文字列から実測します。
- アクション ボタン: ターミナル / 起動 / 停止 / 再起動 / 既定に設定 / エクスプローラー / 場所を移動... / WSL バージョン変更... / 登録解除（選択状態に応じて有効・無効を切替）。

### 5. テーマと DWM
- `AppsUseLightTheme` への自動追従と、システム / ライト / ダークの手動切替は維持しています。ダーク時は `DarkMode_Explorer` / `DarkMode_CFD` と `WM_CTLCOLOR*`（背景・文字色を明示）でコントラストを確保し、黒地に黒文字のような組み合わせは起きません。
- Windows 11 の角丸ウィンドウ（`DWMWA_WINDOW_CORNER_PREFERENCE`）とダーク タイトル バーは維持し、Mica は非透明な標準コントロールとの相性問題を避けるためフラット背景にしています。

## 主な変更ファイル
- `src/ui/fluent.h` / `src/ui/fluent.cpp`: 標準 `BUTTON` クラスの採用、テーマ / フォント メトリクス、純 GDI 描画ヘルパー、ページ ホストの `FillRect` 初期化
- `src/ui/ui_util.h` / `src/ui/ui_util.cpp`: 標準ボタン / チェックボックス ファクトリ、メトリクス ヘルパー、入力プロンプトの標準コントロール化
- `src/ui/main.cpp`: メイン フレーム描画の純 GDI 化、ヘッダー / ドックのメトリクス レイアウト
- `src/ui/page_dashboard.cpp`: 標準 ListView とアクション バーへの書き換え
- `src/ui/page_install.cpp` / `page_transfer.cpp` / `page_templates.cpp` / `page_mount.cpp` / `page_config.cpp` / `page_system.cpp` / `page_settings.cpp` / `dialogs.cpp`: フォント メトリクス ベースのレイアウト、折り返しチェックボックス、実測ボタン幅
- `src/core/ui_layout.h` / `src/core/ui_layout.cpp`: メトリクス指定のヘッダー / ドック高さ対応
- `tests/test_main.cpp`: 新しいレイアウト構成のテストと、オフスクリーン ビットマップの塗りつぶし・GDI+ 不使用を検査するソース監査テスト

## バージョン
- 1.1.2（`VERSION`, `CMakeLists.txt`, リソース (.rc / manifest, 1.1.2.0), `packaging/msix/AppxManifest.xml` (1.1.2.0), インストーラー 1.1.2）

## 検証
- ユニットテスト（`scripts/test-linux.sh`）: 全件通過（checks: 10826, failures: 0）
- 絵文字チェック（`scripts/check-emoji.py .`）: 0 件
- MSIX 資産チェック（`scripts/check-msix-assets.py`）: OK（Version 1.1.2.0）
- Windows クロスビルド（LLVM-MinGW、`-Wall -Wextra`）: 警告 0 / エラー 0
- `CreateCompatibleBitmap` の直後に背景塗りつぶしが漏れている箇所: 0 件（grep およびユニットテストで確認）
- `makensis -WX wsl-gui-manager.nsi`: 警告 0 / エラー 0
- GitHub Actions（MSVC CI）: 成功

## Code signing policy

Free code signing provided by SignPath.io, certificate by SignPath Foundation

- 本プロジェクトは OSS 向け無料コード署名（SignPath Foundation）への申請を準備中です。承認前の公開ビルド（本 v1.1.2 を含む）は未署名で、承認後に公式リリースのインストーラー / 実行ファイルが SignPath.io 経由で署名されます。
- Committers, reviewers, and approvers: [@hikaproj](https://github.com/hikaproj) (https://github.com/hikaproj)
- Privacy policy: This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.
- 詳細: [docs/code-signing-policy.md](https://github.com/hikaproj/wsl-gui-manager/blob/main/docs/code-signing-policy.md)

## ダウンロード
- `WSL-GUI-Manager-Setup-1.1.2.exe`: インストーラー（新規 / 更新 / 修復、アンインストーラー付き）
- `WSL-GUI-Manager-Portable-1.1.2.zip`: ポータブル版
- `WSL-GUI-Manager-Source-1.1.2.zip`: ソース一式

## 動作環境
- Windows 10 バージョン 2004 (ビルド 19041) 以降 / Windows 11 (x64)、WSL2
