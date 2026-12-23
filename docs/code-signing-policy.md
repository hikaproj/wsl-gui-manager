# Code signing policy

WSL GUI Manager is an open source project (MIT License) maintained by Hikaproj.
The project is preparing an application for the free code signing program for open source
projects offered by SignPath Foundation. Until that application is approved, published
release binaries are not code-signed. Once approved, official release builds (the NSIS
installer and the application executable) will be signed through SignPath.io with a
certificate issued to SignPath Foundation.

## Signing statement

Free code signing provided by SignPath.io, certificate by SignPath Foundation

Status (2026-12-23): application in preparation; SignPath Foundation approval pending.
This statement describes the signing arrangement that applies to official releases
after approval. Builds downloaded before that approval, or built locally from source,
are unsigned.

## Team roles and members

- Committers, reviewers, and approvers: [@hikaproj](https://github.com/hikaproj) (https://github.com/hikaproj)

WSL GUI Manager is a single-maintainer project, so @hikaproj holds all three roles:
commit access to the repository, review of changes proposed by others, and manual
approval of each signing request.

## Privacy policy

This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

WSL GUI Manager is a local native Windows desktop application. It communicates over the
network only when the user explicitly performs an action that needs it:

- fetching the online distribution list (`wsl --list --online`) and updating WSL
  (`wsl --update`)
- running `wsl.exe` commands that access the network, or registering/copying templates
  that the user selects
- opening the project's GitHub page from the installer finish page or the app entry
  (only when the link is clicked)

The application does not contain telemetry, analytics, or automatic update checks, and
it does not send user data to the maintainer or any third party.

## Build and signing process

- Official binaries are built from the source code in this repository
  (https://github.com/hikaproj/wsl-gui-manager) by the GitHub Actions workflow
  `.github/workflows/build.yml` (MSVC) and by the cross-build scripts under `scripts/`.
- After SignPath onboarding, each release signing request requires manual approval by
  the approver listed above, and the signing is performed by SignPath.io using the
  SignPath Foundation certificate.
- The binaries do not bundle third-party proprietary components; see
  `THIRD-PARTY-NOTICES.md` for the components and licenses used.

---

## 日本語要約

- 本プロジェクトは OSS 向け無料コード署名（SignPath Foundation）への申請を準備中です。
  承認前の公開ビルドは未署名で、承認後に公式リリースのインストーラー・実行ファイルが
  SignPath.io 経由（証明書は SignPath Foundation 発行）で署名されます。上記の
  "Free code signing provided by SignPath.io, certificate by SignPath Foundation" は
  承認後に適用される署名の案内です。
- Team roles: Committers / Reviewers / Approvers はすべて [@hikaproj](https://github.com/hikaproj)
  （ https://github.com/hikaproj ）。単独メンテナーのため 3 役を兼任しています。
- Privacy policy: "This program will not transfer any information to other networked systems
  unless specifically requested by the user or the person installing or operating it."
  通信は、ユーザーが明示的に実行した操作（オンライン一覧の取得、WSL の更新、テンプレート登録など）
  のときだけです。テレメトリー・解析・自動更新チェックはありません。第三者や開発者へ
  ユーザー情報を送信しません。
- リリースのバイナリはこのリポジトリのソースコードから GitHub Actions（MSVC）および
  `scripts/` のクロスビルドで生成されます。承認後は署名リクエストごとに上記の Approver が
  手動で承認します。
