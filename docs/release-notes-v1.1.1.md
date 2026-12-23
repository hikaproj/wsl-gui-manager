# WSL GUI Manager v1.1.1

インストーラー / アンインストーラーが進捗 0% のまま固まる不具合を修正したホットフィックスです。v1.0.0 からの更新、v1.1.0 からの更新のどちらでも安全にインストールできます。

## 修正内容

### インストーラーのハングを修正
- インストール開始直後（ログを 1 行も出さない位置）で、旧版の `"$INSTDIR\WSL-GUI-Manager.exe" --quit` をタイムアウト無しで実行していたのが原因でした。`--quit` を知らない v1.0.0 は GUI ウィンドウを開くだけで終了しないため、`nsExec` が永遠に待ち続けていました。
- `StopRunningApp`（インストーラー）と `un.StopRunningApp`（アンインストーラー）を両方書き直しました。
  - `--quit` はインストール済みの `DisplayVersion` が 1.1.0 以降のときだけ送ります（`VersionCompare` で `1.1.0` と比較。旧版や不明なバージョンには絶対に送りません）。
  - 外部コマンドはすべて `nsExec::ExecToStack /TIMEOUT=4000` と Windows システム フォルダーのフル パス（`$SYSDIR\tasklist.exe` / `$SYSDIR\taskkill.exe`）で実行します。稼働中かどうかの確認（`tasklist /FI "IMAGENAME eq WSL-GUI-Manager.exe" /NH`）→ 正常終了要求（`taskkill /IM ... /T`）→ まだ残っている場合のみ強制終了（`taskkill /IM ... /T /F`）の順です。
  - タイムアウトやエラーが起きてもインストーラーは止まらず、状態をログに出して先へ進みます。
  - EXE を上書きする前に書き込み可能か確認し、ロックが残っている場合のみ追加で強制終了を試みます。
  - インストール サイズ計算の `_AddInstalledSize` は、ファイルが存在し `FileOpen` に成功した場合のみ `FileSeek` するようにしました。

### 進行状況をログに表示
- 「インストールしています」「実行中の WSL GUI Manager を確認しています」「正常終了を要求しています」「ウィンドウを閉じています」「強制終了しています」「ファイルを配置しています」「ショートカットを作成しています」「アンインストーラーを作成しています」「インストール サイズを計算しています」「レジストリに登録しています」「完了」などの 18 個のメッセージを 8 言語で追加しました。
- アンインストーラー側も「アンインストールしています」「レジストリとショートカットを削除しています」「ファイルを削除しています」「設定とログを削除しています」「完了」を表示します。

### バージョン
- 1.1.1（`VERSION`, `CMakeLists.txt`, リソース (.rc / manifest, 1.1.1.0), `packaging/msix/AppxManifest.xml` (1.1.1.0), インストーラー 1.1.1）

## 検証
- ユニットテスト（`scripts/test-linux.sh`）: 全件通過
- 絵文字チェック（`scripts/check-emoji.py .`）: 0 件
- MSIX 資産チェック（`scripts/check-msix-assets.py`）: OK（Version 1.1.1.0）
- Windows クロスビルド（LLVM-MinGW、`-Wall -Wextra`）: 警告 0 / エラー 0
- `makensis -WX wsl-gui-manager.nsi`: 警告 0 / エラー 0
- GitHub Actions（MSVC CI）: 成功

## Code signing policy

Free code signing provided by SignPath.io, certificate by SignPath Foundation

- 本プロジェクトは OSS 向け無料コード署名（SignPath Foundation）への申請を準備中です。承認前の公開ビルド（本 v1.1.1 を含む）は未署名で、承認後に公式リリースのインストーラー / 実行ファイルが SignPath.io 経由で署名されます。
- Committers, reviewers, and approvers: [@hikaproj](https://github.com/hikaproj) (https://github.com/hikaproj)
- Privacy policy: This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.
- 詳細: [docs/code-signing-policy.md](https://github.com/hikaproj/wsl-gui-manager/blob/main/docs/code-signing-policy.md)

## ダウンロード
- `WSL-GUI-Manager-Setup-1.1.1.exe`: インストーラー（新規 / 更新 / 修復、アンインストーラー付き）
- `WSL-GUI-Manager-Portable-1.1.1.zip`: ポータブル版
- `WSL-GUI-Manager-Source-1.1.1.zip`: ソース一式

## 動作環境
- Windows 10 バージョン 2004 (ビルド 19041) 以降 / Windows 11 (x64)、WSL2
