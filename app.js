/* WSL GUI Manager introduction site - language switcher (ja / en).
   No external dependencies. Japanese is the default language in index.html. */
(function () {
  "use strict";

  var STORAGE_KEY = "wslgm-site-lang";

  var META = {
    ja: {
      title: "WSL GUI Manager - WSL2 を管理する軽量ネイティブ Windows GUI アプリ (C++17 / MIT)",
      description: "WSL GUI Manager は WSL2 を管理する軽量ネイティブ Windows アプリ（純 C++17・約 2.3 MB）。ディストリビューションの起動・停止、インストール、.wslconfig / wsl.conf エディタ、テンプレート管理、VHDX 圧縮、トレイ常駐、8 言語 UI に対応。MIT ライセンス、無料。",
      ogTitle: "WSL GUI Manager - 軽量ネイティブ WSL2 GUI アプリ (C++17 / MIT)",
      ogDescription: "WSL2 の管理を 1 つのネイティブ Windows アプリに。約 2.3 MB・純 C++17 製、全 wsl.exe コマンド対応、.wslconfig / wsl.conf エディタ、テンプレート管理、VHDX 圧縮、トレイ常駐、8 言語 UI。MIT ライセンス。",
      toggleLabel: "English",
      toggleAria: "Switch language to English"
    },
    en: {
      title: "WSL GUI Manager - Lightweight native WSL2 GUI app for Windows (C++17 / MIT)",
      description: "WSL GUI Manager is a lightweight native Windows app for managing WSL2 (pure C++17, about 2.3 MB). Start and stop distributions, install new ones, edit .wslconfig and wsl.conf, manage templates, compact VHDX files, stay in the tray and use an 8-language UI. MIT License, free.",
      ogTitle: "WSL GUI Manager - Lightweight native WSL2 GUI app for Windows (C++17 / MIT)",
      ogDescription: "Everyday WSL2 management in one native Windows app: about 2.3 MB, pure C++17, full wsl.exe coverage, .wslconfig / wsl.conf editor, template management, VHDX compaction, tray resident and 8-language UI. MIT License.",
      toggleLabel: "日本語",
      toggleAria: "日本語に切り替える"
    }
  };

  var I18N = {
    ja: {
      "a11y.skip": "本文へスキップ",
      "nav.features": "特徴",
      "nav.details": "機能一覧",
      "nav.download": "ダウンロード",
      "nav.install": "インストール",
      "nav.signing": "コード署名",

      "hero.badge": "v1.1.2 公開",
      "hero.badgeDate": "2026-12-23",
      "hero.lead": "WSL2 の管理を、ネイティブの軽さでひとつに。",
      "hero.sub": "ディストリビューションの起動・停止からインストール、設定ファイルの編集、テンプレート管理、VHDX 圧縮まで。純 C++17 で書かれた約 2.3 MB の Windows デスクトップ アプリです。",
      "hero.dlSetup": "インストーラーをダウンロード",
      "hero.dlPortable": "ポータブル版をダウンロード",
      "hero.releaseNotes": "v1.1.2 リリースノート",
      "hero.allReleases": "すべてのリリース",
      "hero.repo": "GitHub リポジトリ",
      "hero.unsigned": "現行ビルドは未署名（コード署名を申請中）",
      "hero.chipTray": "トレイ常駐",

      "stat1.label": "配布 EXE のサイズ",
      "stat1.value": "約 2.3 MB",
      "stat1.note": "静的リンク、追加ランタイム不要",
      "stat2.label": "UI 言語",
      "stat2.note": "日本語 / English / 中文 / 한국어 / ES / FR / DE",
      "stat3.label": "ユニットテスト",
      "stat3.note": "チェック全件通過",
      "stat4.label": "ライセンス",
      "stat4.note": "無料・オープンソース",

      "features.eyebrow": "主な特徴",
      "features.title": "Windows ネイティブの軽さと、WSL2 管理に必要な機能をひとつに",
      "features.lead": "Electron も WebView2 も Qt も .NET も使いません。OS 標準の DLL だけで動く約 2.3 MB の実行ファイルが、wsl.exe の操作をすべて GUI から扱えるようにします。",

      "f1.title": "純 C++17・超軽量ネイティブ",
      "f1.desc": "Electron・WebView2・Qt・.NET は不使用。配布 EXE は約 2.3 MB で、静的リンクのため追加ランタイムは不要です。トレイ常駐中も 20 秒ごとに <code>wsl --list --verbose</code> を 1 回実行するだけの軽さです。",
      "f2.title": "全 wsl.exe コマンド対応",
      "f2.desc": "インストール、起動・停止・既定設定、エクスポート / インポート、VHDX 登録、マウント、移動、サイズ変更、更新、ステータスまで。Microsoft Learn の WSL ドキュメントに載るコマンドとオプションを GUI から実行でき、生成コマンドをリアルタイムにプレビューします。",
      "f3.title": ".wslconfig & wsl.conf エディタ",
      "f3.desc": ".wslconfig の 42 キーと /etc/wsl.conf の 19 キーを、8 言語の説明付きフォームで編集。型・範囲・選択肢を検証し、コメントと未知のキーを保持したまま、保存前にバックアップ（.bak）を作成します。",
      "f4.title": "テンプレート管理 & VHDX 圧縮",
      "f4.desc": ".tar / .tar.gz / .tar.xz / .tar.zst / .wsl / .vhdx のテンプレートを一覧・検索し、ワンクリックでインポート画面へ。VHDX は Optimize-VHD（Hyper-V モジュールがない環境では diskpart compact vdisk）で UAC 昇格して圧縮します。",
      "f5.title": "システムトレイ常駐",
      "f5.desc": "閉じても通知領域に常駐し、トレイのメニューから各ディストリビューションの起動・停止、ターミナル、エクスプローラーを操作できます。稼働状態でアイコンのバッジが変わり、ログオン時の自動起動にも対応します。",
      "f6.title": "8 言語 UI とライト / ダーク対応",
      "f6.desc": "日本語・English・简体中文・繁體中文・한국어・Español・Français・Deutsch。ライト / ダーク テーマは Windows の設定に自動追従し、設定画面・サイドバー・トレイ メニューから手動で切り替えることもできます。",

      "details.eyebrow": "機能一覧と動作要件",
      "details.title": "必要な操作は、ほぼすべて GUI から",
      "details.lead": "wsl.exe のコマンドと Microsoft Learn の WSL 設定項目を画面にマッピングし、生成されるコマンドを常に確認できます。対応範囲は <a href=\"https://github.com/hikaproj/wsl-gui-manager/blob/main/docs/wsl-command-coverage.md\" rel=\"noopener\">WSL コマンド対応表</a> にまとめています。",
      "details.funcTitle": "機能一覧",
      "details.specTitle": "動作要件・仕様",

      "d1.title": "ダッシュボード",
      "d1.desc": "ディストリビューション一覧（名前・状態・WSL バージョン・既定・VHDX の場所・ディスク サイズ）、検索、起動 / 停止 / 再起動 / すべて停止 / 既定に設定 / 登録解除 / WSL バージョン変更 / 場所の移動。",
      "d2.title": "CUI を開く",
      "d2.desc": "ターミナル（Windows Terminal / PowerShell 7 / Windows PowerShell / コマンド プロンプト / 標準コンソール）、ユーザー、開始ディレクトリ、シェルの種類、実行コマンド、システム配布を指定して起動。",
      "d3.title": "新規作成・インストール",
      "d3.desc": "オンライン一覧（<code>wsl --list --online</code>）から検索し、<code>--distribution</code> / <code>--name</code> / <code>--location</code> / <code>--from-file</code> / <code>--version</code> / <code>--vhd-size</code> / <code>--fixed-vhd</code> / <code>--web-download</code> / <code>--no-launch</code> などを指定して <code>wsl --install</code> を実行。",
      "d4.title": "インポート・エクスポート・管理",
      "d4.desc": "tar / VHDX のエクスポートとインポート、既存 VHDX の登録（<code>--import-in-place</code>）、<code>--manage</code>（move / set-sparse / set-default-user / resize）。",
      "d5.title": "ディスク・VHD マウント",
      "d5.desc": "<code>wsl --mount</code> の全引数（ディスク / VHD パス、<code>--vhd</code>、<code>--bare</code>、<code>--type</code>、<code>--options</code>、<code>--partition</code>、<code>--name</code>）、<code>wsl --unmount</code>、物理ディスク一覧の取得。",
      "d6.title": "システム・コマンド ランナー",
      "d6.desc": "<code>wsl --status</code> / <code>--version</code> / <code>--update</code> / <code>--shutdown</code> / <code>--set-default-version</code> / デバッグ シェル。任意の引数を渡すカスタム ランナーでは、実行ログと終了コードを表示。",
      "d7.title": "設定と起動オプション",
      "d7.desc": "表示言語（8 言語）、テーマ（システム / ライト / ダーク）、テンプレート保存先、既定のインストール先、自動起動。コマンドライン引数は <code>--tray</code> / <code>--minimized</code> / <code>--distro &lt;name&gt;</code> / <code>--version</code> / <code>--help</code>。",

      "s1.dt": "対応 OS",
      "s1.dd": "Windows 10 バージョン 2004（ビルド 19041）以降 / Windows 11（x64）",
      "s2.dt": "前提",
      "s2.dd": "WSL2（<code>wsl.exe</code>）",
      "s3.dt": "実行ファイル",
      "s3.dd": "約 2.3 MB、静的リンク。依存は Windows 標準の DLL（KERNEL32 / USER32 / GDI32 / COMCTL32 / SHELL32 / ADVAPI32 など）のみで、VC++ 再頒布可能パッケージは不要です。",
      "s4.dt": "実装",
      "s4.dd": "C++17 / Win32 API / Common Controls v6。CMake と MSVC または MinGW-w64 でビルド",
      "s5.dt": "ライセンス",
      "s5.dd": "MIT License（Copyright (c) 2026 Hikaproj）",
      "s6.dt": "テレメトリー",
      "s6.dd": "なし。アクセス解析・自動更新チェックは含みません。",
      "s7.dt": "ネットワーク通信",
      "s7.dd": "ユーザーが明示的に実行した操作のときだけ（オンライン一覧の取得、WSL の更新、GitHub リンクのクリックなど）。",
      "s8.dt": "テスト",
      "s8.dd": "ユニットテスト 10,826 チェック（コマンド生成・引数クォート・INI 検証・i18n 3,040 セル・DPI レイアウトなど）",

      "download.eyebrow": "ダウンロード",
      "download.title": "最新リリース v1.1.2（2026-12-23）",
      "download.lead": "Windows 10 / 11（x64）向け。配布ファイルはすべて GitHub Releases から直接ダウンロードできます。",
      "dl1.pill": "推奨",
      "dl1.title": "インストーラー",
      "dl1.desc": "8 言語 UI の NSIS インストーラー。MIT ライセンス表示、アンインストーラー付き。既定のインストール先は <code>%LOCALAPPDATA%\\Programs\\WSL GUI Manager</code> で、管理者権限は不要です。",
      "dl1.btn": "Setup をダウンロード (.exe)",
      "dl2.title": "ポータブル版",
      "dl2.desc": "インストール不要で使える zip。EXE・LICENSE・THIRD-PARTY-NOTICES・README が入っています。展開して <code>WSL-GUI-Manager.exe</code> を実行するだけです。",
      "dl2.btn": "ポータブル版をダウンロード (.zip)",
      "dl3.title": "ソースコード",
      "dl3.desc": "自分でビルドしたい方向けのソース一式。CMake と MSVC または MinGW-w64 でビルドできます。リポジトリは公開されているので、クローンしても取得できます。",
      "dl3.btn": "ソースをダウンロード (.zip)",
      "checksum.title": "SHA-256 チェックサム（v1.1.2）",
      "checksum.file": "ファイル",
      "checksum.note": "確認するには PowerShell で <code>Get-FileHash .\\WSL-GUI-Manager-Setup-1.1.2.exe -Algorithm SHA256</code> を実行し、上の値と一致するか照合してください。ダウンロードしたファイルの SHA-256 は <code>SHA256SUMS.txt</code>（リリース添付）でも配布しています。",
      "download.releaseLinks": "リリース情報",
      "download.link.release": "v1.1.2 のリリースページ",
      "download.link.all": "すべてのリリース",
      "download.link.changelog": "変更履歴（CHANGELOG）",
      "download.link.thirdparty": "サードパーティ通知",
      "download.link.license": "MIT ライセンス全文",
      "download.unsignedNote": "現在のビルドは未署名です（SignPath Foundation への署名申請を準備中）。初回実行時に SmartScreen の警告が表示される場合があります。<a href=\"#code-signing\">コード署名ポリシー</a> を参照してください。",

      "install.eyebrow": "インストール",
      "install.title": "新規インストール・更新・安全なアンインストール",
      "install.lead": "インストーラーは既存のインストールを検出し、新規インストール・更新・再インストール（修復）を自動で判別します。各ステップはログに表示され、プログレスバーとともに進行します。",
      "inst1.title": "新規インストール",
      "inst1.s1": "<code>WSL-GUI-Manager-Setup-1.1.2.exe</code> を実行します。",
      "inst1.s2": "表示言語とインストール先を確認します（既定: <code>%LOCALAPPDATA%\\Programs\\WSL GUI Manager</code>、管理者権限は不要）。ログオン時の自動起動もここで選べます。",
      "inst1.s3": "完了後、スタート メニューまたはデスクトップのショートカットから起動します。",
      "inst1.note": "初回起動時に WSL とインストール済みのディストリビューションを自動で検出します。",
      "inst2.title": "更新（アップデート）",
      "inst2.s1": "新しいバージョンの Setup を実行するだけです。",
      "inst2.s2": "インストーラーは実行中の WSL GUI Manager（トレイ常駐を含む）をタイムアウト付きで安全に終了してからファイルを置き換えます。",
      "inst2.s3": "設定（<code>%APPDATA%\\WSL-GUI-Manager</code>）とテンプレートは保持されます。v1.0.0 の設定も初回起動時に自動で引き継がれます。",
      "inst2.note": "確認画面で「更新」モードが表示され、現在のバージョンと新しいバージョンを確認できます。",
      "inst3.title": "アンインストール",
      "inst3.s1": "「設定 &gt; アプリ &gt; インストールされているアプリ」から WSL GUI Manager を選んでアンインストールするか、インストール先の <code>uninstall.exe</code> を実行します。",
      "inst3.s2": "設定とログを削除するかを選択できます（既定は保持）。",
      "inst3.s3": "実行中のプロセスはタイムアウト付きで安全に停止してから削除されます。",
      "inst3.note": "QuietUninstallString に対応しており、サイレント アンインストールも利用できます。",

      "signing.eyebrow": "Code signing policy",
      "signing.title": "コード署名ポリシーとプライバシー",
      "signing.lead": "WSL GUI Manager は MIT ライセンスのオープンソース プロジェクト（Hikaproj が維持）です。SignPath Foundation が提供するオープンソース向け無料コード署名プログラムへの申請を準備しています。",
      "signing.statementLabel": "署名の表明",
      "signing.statusTitle": "申請状況: 準備中・承認待ち",
      "signing.statusDesc": "SignPath Foundation への申請は準備中で、承認はまだ得られていません。現在公開している v1.1.2 のビルドは未署名です。承認後は、公式リリースのインストーラーと実行ファイルが SignPath.io 経由で署名されます（証明書は SignPath Foundation 発行）。上記の署名文は承認後の公式リリースに適用されます。未署名の間は、初回ダウンロード時に Windows の SmartScreen などで警告が表示される場合があります。",
      "signing.rolesTitle": "Committers, reviewers, and approvers",
      "signing.rolesDesc": "単独メンテナーのプロジェクトのため、コミット権限、変更のレビュー、署名リクエストの手動承認の 3 役をすべて @hikaproj が担います。",
      "signing.privacyTitle": "プライバシー ポリシー",
      "signing.privacyDesc": "WSL GUI Manager はローカルのネイティブ Windows デスクトップ アプリです。テレメトリー、アクセス解析、自動更新チェックは含みません。通信が発生するのは、ユーザーが明示的に実行した操作のときだけです。",
      "signing.p1": "オンライン一覧の取得（<code>wsl --list --online</code>）と WSL の更新（<code>wsl --update</code>）",
      "signing.p2": "ユーザーが選んだテンプレートの登録・コピー、およびネットワークにアクセスする <code>wsl.exe</code> コマンドの実行",
      "signing.p3": "インストーラーの完了画面やアプリ内の GitHub ページへのリンクをクリックしたとき",
      "signing.privacyNote": "開発者や第三者へユーザー情報を送信することはありません。",
      "signing.policyLink": "コード署名ポリシー全文 (docs/code-signing-policy.md)",

      "footer.coverage": "WSL コマンド対応表",
      "footer.privacy": "プライバシー",
      "footer.signing": "コード署名ポリシー",
      "footer.license": "ライセンス",
      "footer.legal": "WSL and Windows are trademarks of Microsoft Corporation. This project is an independent open-source project and is not affiliated with or endorsed by Microsoft."
    },

    en: {
      "a11y.skip": "Skip to content",
      "nav.features": "Features",
      "nav.details": "Feature list",
      "nav.download": "Download",
      "nav.install": "Install",
      "nav.signing": "Code signing",

      "hero.badge": "v1.1.2 released",
      "hero.badgeDate": "2026-12-23",
      "hero.lead": "Everyday WSL2 management, in one lightweight native app.",
      "hero.sub": "Start and stop distributions, install new ones, edit configuration files, manage templates and compact VHDX disks. A 2.3 MB Windows desktop app written in pure C++17.",
      "hero.dlSetup": "Download installer",
      "hero.dlPortable": "Download portable build",
      "hero.releaseNotes": "v1.1.2 release notes",
      "hero.allReleases": "All releases",
      "hero.repo": "GitHub repository",
      "hero.unsigned": "Current builds are unsigned (code signing application pending)",
      "hero.chipTray": "Tray resident",

      "stat1.label": "Distributed EXE size",
      "stat1.value": "~2.3 MB",
      "stat1.note": "Statically linked, no extra runtime",
      "stat2.label": "UI languages",
      "stat2.note": "Japanese / English / Chinese / Korean / ES / FR / DE",
      "stat3.label": "Unit test checks",
      "stat3.note": "all passing",
      "stat4.label": "License",
      "stat4.note": "Free and open source",

      "features.eyebrow": "Key features",
      "features.title": "Windows-native lightness with everything you need to manage WSL2",
      "features.lead": "No Electron, no WebView2, no Qt, no .NET. A 2.3 MB executable that depends only on standard Windows DLLs puts wsl.exe commands at your fingertips.",

      "f1.title": "Pure C++17, tiny native app",
      "f1.desc": "No Electron, WebView2, Qt or .NET. The distributed EXE is about 2.3 MB and statically linked, so no extra runtime is needed. While resident in the tray it only runs <code>wsl --list --verbose</code> once every 20 seconds.",
      "f2.title": "Full wsl.exe command coverage",
      "f2.desc": "Install, start, stop and set defaults, export and import, register VHDX files, mount disks, move, resize, update and check status. Commands and options from the Microsoft Learn WSL documentation are available in the GUI, with a live preview of the generated command.",
      "f3.title": ".wslconfig & wsl.conf editor",
      "f3.desc": "Edit 42 keys of .wslconfig and 19 keys of /etc/wsl.conf in forms with explanations in 8 languages. Values are validated for type, range and choices; comments and unknown keys are preserved, and a backup (.bak) is written before saving.",
      "f4.title": "Template management & VHDX compaction",
      "f4.desc": "Browse and search .tar, .tar.gz, .tar.xz, .tar.zst, .wsl and .vhdx templates, then send one straight to the import page. VHDX files are compacted with Optimize-VHD (or diskpart compact vdisk when the Hyper-V module is unavailable) through a UAC elevation prompt.",
      "f5.title": "System tray resident",
      "f5.desc": "Closing the window keeps the app in the notification area. The tray menu starts and stops each distribution and opens its terminal or Explorer folder. The icon badge reflects running state, and optional autostart runs it at logon.",
      "f6.title": "8-language UI with light and dark themes",
      "f6.desc": "Japanese, English, Simplified Chinese, Traditional Chinese, Korean, Spanish, French and German. Light and dark themes follow the Windows setting automatically and can also be switched manually from Settings, the sidebar or the tray menu.",

      "details.eyebrow": "Features and requirements",
      "details.title": "Almost every operation, straight from the GUI",
      "details.lead": "wsl.exe commands and the WSL settings from Microsoft Learn are mapped to screens, and you can always see the command that will be generated. The full mapping is in the <a href=\"https://github.com/hikaproj/wsl-gui-manager/blob/main/docs/wsl-command-coverage.md\" rel=\"noopener\">WSL Command Coverage</a> document.",
      "details.funcTitle": "Feature list",
      "details.specTitle": "Requirements and specifications",

      "d1.title": "Dashboard",
      "d1.desc": "Distribution list (name, state, WSL version, default, VHDX location, disk size), search, start / stop / restart / shut down all / set default / unregister / change WSL version / move location.",
      "d2.title": "Open a CUI",
      "d2.desc": "Launch with a terminal (Windows Terminal, PowerShell 7, Windows PowerShell, Command Prompt or standard console), user, starting directory, shell type, command to run and system distribution.",
      "d3.title": "Create and install",
      "d3.desc": "Search the online list (<code>wsl --list --online</code>) and run <code>wsl --install</code> with <code>--distribution</code>, <code>--name</code>, <code>--location</code>, <code>--from-file</code>, <code>--version</code>, <code>--vhd-size</code>, <code>--fixed-vhd</code>, <code>--web-download</code>, <code>--no-launch</code> and more.",
      "d4.title": "Import, export and manage",
      "d4.desc": "Export and import tar or VHDX images, register an existing VHDX (<code>--import-in-place</code>) and use <code>--manage</code> (move, set-sparse, set-default-user, resize).",
      "d5.title": "Disk and VHD mounting",
      "d5.desc": "Every <code>wsl --mount</code> option (disk or VHD path, <code>--vhd</code>, <code>--bare</code>, <code>--type</code>, <code>--options</code>, <code>--partition</code>, <code>--name</code>), <code>wsl --unmount</code>, and a list of physical disks.",
      "d6.title": "System and command runner",
      "d6.desc": "<code>wsl --status</code>, <code>--version</code>, <code>--update</code>, <code>--shutdown</code>, <code>--set-default-version</code> and the debug shell. The custom runner passes any arguments to wsl.exe and shows the run log and exit code.",
      "d7.title": "Settings and startup options",
      "d7.desc": "Display language (8 languages), theme (System / Light / Dark), template folder, default install location and autostart. Command-line options: <code>--tray</code>, <code>--minimized</code>, <code>--distro &lt;name&gt;</code>, <code>--version</code>, <code>--help</code>.",

      "s1.dt": "Supported OS",
      "s1.dd": "Windows 10 version 2004 (build 19041) or later / Windows 11 (x64)",
      "s2.dt": "Requirement",
      "s2.dd": "WSL2 (<code>wsl.exe</code>)",
      "s3.dt": "Executable",
      "s3.dd": "About 2.3 MB, statically linked. Depends only on standard Windows DLLs (KERNEL32, USER32, GDI32, COMCTL32, SHELL32, ADVAPI32 and others); no Visual C++ redistributable is required.",
      "s4.dt": "Built with",
      "s4.dd": "C++17, Win32 API, Common Controls v6. CMake with MSVC or MinGW-w64",
      "s5.dt": "License",
      "s5.dd": "MIT License (Copyright (c) 2026 Hikaproj)",
      "s6.dt": "Telemetry",
      "s6.dd": "None. No analytics and no automatic update checks.",
      "s7.dt": "Network access",
      "s7.dd": "Only when you explicitly run an action that needs it (fetching the online list, updating WSL, clicking a GitHub link, and so on).",
      "s8.dt": "Tests",
      "s8.dd": "10,826 unit test checks (command generation, argument quoting, INI validation, 3,040 i18n cells, DPI layout and more)",

      "download.eyebrow": "Download",
      "download.title": "Latest release v1.1.2 (2026-12-23)",
      "download.lead": "For Windows 10 / 11 (x64). Every file is downloaded directly from GitHub Releases.",
      "dl1.pill": "Recommended",
      "dl1.title": "Installer",
      "dl1.desc": "NSIS installer with an 8-language UI, MIT license notice and uninstaller. The default install folder is <code>%LOCALAPPDATA%\\Programs\\WSL GUI Manager</code>; administrator rights are not required.",
      "dl1.btn": "Download Setup (.exe)",
      "dl2.title": "Portable",
      "dl2.desc": "A zip that runs without installation. It contains the EXE, LICENSE, THIRD-PARTY-NOTICES and README. Unzip it and run <code>WSL-GUI-Manager.exe</code>.",
      "dl2.btn": "Download portable (.zip)",
      "dl3.title": "Source code",
      "dl3.desc": "Source archive for building it yourself with CMake and MSVC or MinGW-w64. You can also clone the public repository.",
      "dl3.btn": "Download source (.zip)",
      "checksum.title": "SHA-256 checksums (v1.1.2)",
      "checksum.file": "File",
      "checksum.note": "To verify, run <code>Get-FileHash .\\WSL-GUI-Manager-Setup-1.1.2.exe -Algorithm SHA256</code> in PowerShell and compare the value with the table above. The SHA-256 of each downloaded file is also distributed as <code>SHA256SUMS.txt</code> in the release attachments.",
      "download.releaseLinks": "Release information",
      "download.link.release": "v1.1.2 release page",
      "download.link.all": "All releases",
      "download.link.changelog": "Changelog",
      "download.link.thirdparty": "Third-party notices",
      "download.link.license": "MIT License text",
      "download.unsignedNote": "Current builds are unsigned (the SignPath Foundation signing application is in preparation). Windows SmartScreen may show a warning on first run. See the <a href=\"#code-signing\">code signing policy</a>.",

      "install.eyebrow": "Install",
      "install.title": "Fresh install, updates and clean uninstall",
      "install.lead": "The installer detects an existing installation and automatically chooses fresh install, update or reinstall (repair). Every step is written to the log and advances the progress bar.",
      "inst1.title": "Fresh install",
      "inst1.s1": "Run <code>WSL-GUI-Manager-Setup-1.1.2.exe</code>.",
      "inst1.s2": "Choose the display language and install folder (default: <code>%LOCALAPPDATA%\\Programs\\WSL GUI Manager</code>, no administrator rights needed). You can also enable autostart at logon here.",
      "inst1.s3": "After it finishes, start the app from the Start menu or desktop shortcut.",
      "inst1.note": "On first launch it detects WSL and the installed distributions automatically.",
      "inst2.title": "Update",
      "inst2.s1": "Just run the Setup of the new version.",
      "inst2.s2": "The installer stops any running WSL GUI Manager (including the tray instance) safely with timeouts before replacing files.",
      "inst2.s3": "Settings (<code>%APPDATA%\\WSL-GUI-Manager</code>) and templates are kept. Settings from v1.0.0 are migrated automatically on first launch.",
      "inst2.note": "The confirmation page shows the \"Update\" mode with the current and new versions.",
      "inst3.title": "Uninstall",
      "inst3.s1": "Open Settings &gt; Apps &gt; Installed apps, select WSL GUI Manager and uninstall it, or run <code>uninstall.exe</code> in the install folder.",
      "inst3.s2": "You can choose whether to remove settings and logs (kept by default).",
      "inst3.s3": "Any running process is stopped safely with timeouts before files are removed.",
      "inst3.note": "QuietUninstallString is supported for silent uninstallation.",

      "signing.eyebrow": "Code signing policy",
      "signing.title": "Code signing policy and privacy",
      "signing.lead": "WSL GUI Manager is an MIT-licensed open-source project maintained by Hikaproj. It is preparing an application for the free code signing program for open source projects offered by SignPath Foundation.",
      "signing.statementLabel": "Signing statement",
      "signing.statusTitle": "Status: in preparation, approval pending",
      "signing.statusDesc": "The application to SignPath Foundation is in preparation and has not been approved yet. The currently published v1.1.2 builds are unsigned. Once approved, official release installers and executables will be signed through SignPath.io with a certificate issued to SignPath Foundation; the statement above applies to those official releases after approval. Until then, Windows SmartScreen and similar prompts may warn on first download.",
      "signing.rolesTitle": "Committers, reviewers, and approvers",
      "signing.rolesDesc": "This is a single-maintainer project, so @hikaproj holds all three roles: commit access, review of changes and manual approval of each signing request.",
      "signing.privacyTitle": "Privacy policy",
      "signing.privacyDesc": "WSL GUI Manager is a local native Windows desktop application. It contains no telemetry, analytics or automatic update checks. Network communication happens only when the user explicitly performs an action.",
      "signing.p1": "Fetching the online distribution list (<code>wsl --list --online</code>) and updating WSL (<code>wsl --update</code>)",
      "signing.p2": "Registering or copying a template the user selects, and running <code>wsl.exe</code> commands that access the network",
      "signing.p3": "Clicking a link to the project's GitHub page in the installer finish page or the app",
      "signing.privacyNote": "No user information is sent to the maintainer or any third party.",
      "signing.policyLink": "Full code signing policy (docs/code-signing-policy.md)",

      "footer.coverage": "Command Coverage",
      "footer.privacy": "Privacy",
      "footer.signing": "Code signing policy",
      "footer.license": "License",
      "footer.legal": "WSL and Windows are trademarks of Microsoft Corporation. This project is an independent open-source project and is not affiliated with or endorsed by Microsoft."
    }
  };

  function detectLang() {
    var query = "";
    try {
      query = new URLSearchParams(window.location.search).get("lang") || "";
    } catch (e) {
      query = "";
    }
    query = query.toLowerCase();
    if (query === "ja" || query === "en") {
      return query;
    }
    try {
      var saved = window.localStorage.getItem(STORAGE_KEY);
      if (saved === "ja" || saved === "en") {
        return saved;
      }
    } catch (e) {
      /* storage may be unavailable */
    }
    var nav = (navigator.languages && navigator.languages[0]) || navigator.language || "ja";
    return /^ja\b/i.test(nav) ? "ja" : "en";
  }

  function setMeta(selector, content) {
    var el = document.querySelector(selector);
    if (el) {
      el.setAttribute("content", content);
    }
  }

  function applyLang(lang) {
    var dict = I18N[lang] || I18N.ja;
    var meta = META[lang] || META.ja;

    document.documentElement.lang = lang;

    var nodes = document.querySelectorAll("[data-i18n]");
    for (var i = 0; i < nodes.length; i++) {
      var key = nodes[i].getAttribute("data-i18n");
      if (Object.prototype.hasOwnProperty.call(dict, key)) {
        nodes[i].textContent = dict[key];
      }
    }

    var htmlNodes = document.querySelectorAll("[data-i18n-html]");
    for (var j = 0; j < htmlNodes.length; j++) {
      var htmlKey = htmlNodes[j].getAttribute("data-i18n-html");
      if (Object.prototype.hasOwnProperty.call(dict, htmlKey)) {
        htmlNodes[j].innerHTML = dict[htmlKey];
      }
    }

    document.title = meta.title;
    setMeta('meta[name="description"]', meta.description);
    setMeta('meta[property="og:title"]', meta.ogTitle);
    setMeta('meta[property="og:description"]', meta.ogDescription);
    setMeta('meta[name="twitter:title"]', meta.ogTitle);
    setMeta('meta[name="twitter:description"]', meta.ogDescription);

    var toggle = document.getElementById("lang-toggle");
    var label = document.getElementById("lang-toggle-label");
    if (toggle && label) {
      label.textContent = meta.toggleLabel;
      toggle.setAttribute("aria-label", meta.toggleAria);
      toggle.setAttribute("lang", lang === "ja" ? "en" : "ja");
    }
  }

  function saveLang(lang) {
    try {
      window.localStorage.setItem(STORAGE_KEY, lang);
    } catch (e) {
      /* storage may be unavailable */
    }
  }

  function updateUrl(lang) {
    try {
      var url = new URL(window.location.href);
      if (lang === "en") {
        url.searchParams.set("lang", "en");
      } else {
        url.searchParams.delete("lang");
      }
      window.history.replaceState(null, "", url.pathname + url.search + url.hash);
    } catch (e) {
      /* history API may be unavailable */
    }
  }

  var current = detectLang();
  applyLang(current);

  var button = document.getElementById("lang-toggle");
  if (button) {
    button.addEventListener("click", function () {
      current = current === "en" ? "ja" : "en";
      applyLang(current);
      saveLang(current);
      updateUrl(current);
    });
  }
})();
