# WSL GUI Manager (한국어)

WSL2를 관리하기 위한 가벼운 네이티브 Windows 데스크톱 앱입니다. C++17과 Win32 API만 사용합니다(Electron, WebView2, Qt, .NET 의존 없음).

- 제작: Hikaproj
- 버전: 1.1.2
- 라이선스: MIT License
- 언어: 日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

## v1.1.0 새로운 기능
- v1.1.2 수정: 버튼, 체크박스, 대시보드 목록을 Windows 표준 네이티브 컨트롤로 바꾸고 글꼴 메트릭 기반으로 배치하여 검은 버튼, 잘린 글자/숫자, 깨진 아이콘 문제를 해결했습니다. 사이드바는 깔끔한 텍스트 탐색과 실제 app.ico 아이콘을 사용합니다.
- v1.1.1 핫픽스: v1.0.0에서 업데이트할 때 설치/제거 프로그램이 0%에서 멈추던 문제를 수정했습니다. `--quit`는 v1.1.0 이상에만 보내고, 모든 프로세스 중지 명령에 4초 제한 시간을 적용했으며, 각 단계가 진행 상황을 로그에 기록합니다.
- Fluent Design UI 전면 개편: 벡터 아이콘 사이드바, 페이지 헤더, 둥근 카드, KPI 요약 카드와 배포판 카드 행, 애니메이션 토글 스위치와 사용자 지정 Fluent 버튼.
- Windows를 자동으로 따르는 라이트 / 다크 테마, 설정·사이드바 테마 버튼·트레이 메뉴에서 시스템 / 라이트 / 다크 선택, DWM 다크 타이틀바, Windows 11 둥근 모서리와 Mica 배경 요청, 시스템 강조색.
- 접을 수 있는 도크형 명령 미리보기 및 실행 로그 패널(진행 표시줄, 색상 종료 코드 표시), 얇은 스크롤바.
- 설치 프로그램이 새 설치 / 업데이트(vX.Y.Z -> v1.1.0) / 다시 설치(복구)를 구분하고 실행 중인 앱을 안전하게 종료(`--quit` -> `taskkill /T` -> `/F`)하며 설정과 템플릿을 유지합니다. 제거 프로그램은 설정과 로그 삭제 여부를 선택할 수 있습니다(기본 유지).
- MSIX 패키징 자산과 스크립트 추가. 서명되지 않은 .msix는 설치 전에 서명(자체 서명 후 신뢰 등록 또는 Store 서명)이 필요합니다.
- 새 `--quit` 명령줄 옵션. 설정 파일 위치가 `%APPDATA%\WSL-GUI-Manager\settings.ini`로 변경되며 v1.0.0 설정은 첫 실행 시 자동 이전됩니다.

## 기능

- **대시보드**: 설치된 배포판 목록(이름, 상태, WSL 버전, 기본 여부, VHDX 위치, 디스크 크기), 실시간 검색, 시작 / 중지(`--terminate`) / 다시 시작 / 모두 종료(`--shutdown`) / 기본으로 설정(`--set-default`) / 위치 이동(`--manage --move`) / 등록 해제(`--unregister`) / WSL 버전 변경(`--set-version`), 터미널 앱과 `--user`, `--cd`, `--shell-type`, `--exec`, `--system`을 지정하는 "터미널 열기" 대화상자, 탐색기에서 `\\wsl.localhost\<배포판>` 열기.
- **설치**: 검색 가능한 `wsl --list --online` 목록과 `wsl --install`의 모든 옵션(`--distribution`, `--name`, `--location`, `--from-file`, `--version`, `--vhd-size`, `--fixed-vhd`, `--web-download`, `--no-launch`, `--no-distribution`, `--enable-wsl1`, `--inbox`, WSL 미설치 환경용 기본 `--install`). 명령 미리보기가 실시간으로 갱신되며 복사하거나 실행할 수 있습니다.
- **가져오기 / 내보내기 / 관리**: `--export`(tar 또는 `--vhd`), `--import`(`--vhd`, `--version`), `--import-in-place`, `--manage`(`--move`, `--set-sparse`, `--set-default-user`, `--resize`). VHDX 압축 도우미가 관리자 권한 PowerShell 스크립트를 생성하며(`Optimize-VHD -Mode Full`, Hyper-V 모듈이 없으면 `diskpart compact vdisk`로 대체) UAC 승격으로 실행합니다.
- **템플릿 관리**: 다운로드한 템플릿(`.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.txz`, `.tar.zst`, `.wsl`, `.vhdx`) 보기, 검색, 복사 추가 또는 참조 등록, 삭제. "이 템플릿 사용"으로 가져오기 또는 설치 화면을 자동으로 채웁니다.
- **디스크 / VHD 마운트**: `wsl --mount`의 모든 매개변수(`--vhd`, `--bare`, `--type`, `--options`, `--partition`, `--name`), `wsl --unmount`(경로 지정 또는 모두 해제), 물리적 디스크 목록.
- **설정 편집기**: `.wslconfig` 42개 키(`[wsl2]`, `[general]`, `[experimental]`)와 `wsl.conf` 19개 키(`[automount]`, `[network]`, `[interop]`, `[user]`, `[boot]`, `[gpu]`, `[time]`)를 8개 언어 설명이 있는 폼으로 편집합니다. 형식 및 범위 검증, 기본값, Windows 11 전용 표시, 원본 파일 미리보기, 저장 전 `.bak` 백업을 제공하며 주석과 알 수 없는 키를 보존합니다.
- **시스템**: `wsl --status`, `--version`, `--help`, `--update`(`--pre-release`, `--web-download`), `--set-default-version`, `--shutdown`, `--system`, `--debug-shell`, `hostname -I`, 임의의 `wsl.exe` 인수를 실행하는 사용자 지정 명령 실행기.
- **앱 설정과 알림 영역(트레이)**:
  - 8개 언어 즉시 전환.
  - 템플릿 폴더, 기본 설치 위치, 터미널 앱 선택.
  - `Shell_NotifyIconW`로 트레이 상주: 닫기(X) 또는 최소화 시 트레이에 유지(기본 켬, 변경 가능), 세션당 한 번 조용한 풍선 알림.
  - 트레이 아이콘 왼쪽 클릭 / 더블 클릭으로 창 복원.
  - 다국어 오른쪽 클릭 메뉴: 창 열기, 배포판별 하위 메뉴(터미널 열기 / 시작 / 중지 / 탐색기에서 열기), 모두 종료, 템플릿 관리, 설정, 완전히 종료.
  - 트레이 아이콘 상태 배지: 실행 중인 배포판이 있으면 초록색, 모두 중지되면 회색.
  - Explorer가 다시 시작되면 `TaskbarCreated` 메시지로 트레이 아이콘 자동 복원.
  - **Windows 로그온 시 자동 시작**: `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`에 `"WSL GUI Manager.exe" --tray` 등록(관리자 권한 불필요). 설정 화면과 설치 프로그램 구성 요소에서 설정할 수 있습니다.
  - **단일 인스턴스 제어**: 이름 있는 뮤텍스 `Local\WSLGuiManager.SingleInstance`. 두 번째 실행 시 기존 창을 앞으로 가져오며 `--tray`로 시작하면 조용히 종료합니다.
  - Per-Monitor V2 DPI 인식.

## 명령줄 인수

| 인수 | 설명 |
| --- | --- |
| `--tray` | 알림 영역에만 상주하여 시작 |
| `--minimized` | 트레이로 최소화된 상태로 시작 |
| `--distro <이름>` | 시작 시 배포판 미리 선택 |
| `--version` | 버전 표시 |
| `--help` | 사용법 표시 |

## 아이콘

`assets/app-icon.svg`는 직접 제작한 벡터 디자인입니다(둥근 슬레이트 타일, 청사진 격자, 터미널 프롬프트 `>_`, WSL2 연결을 나타내는 그라데이션 호, 겹친 창 패널). `scripts/make-icon.py`가 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px를 안티에일리어싱으로 렌더링하여 `assets/app.ico`(32비트 ARGB, 256 px는 PNG 압축)와 트레이 상태 아이콘 `assets/tray-running.ico`, `assets/tray-stopped.ico`(16 / 20 / 24 / 32 / 48 px)를 생성합니다.

## 빌드 및 테스트

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh`: MinGW-w64 크로스 컴파일.
- `scripts/test-linux.sh`: 핵심 단위 테스트 실행(384개 검사: 명령 생성과 인용, UTF-16LE/UTF-8 파싱, INI 왕복과 검증, 템플릿 저장소, 설정, 트레이 모델과 인수 파싱, 8개 언어 349개 키 / 2,792개 셀 완결성 및 이모지 0개).
- `python3 scripts/check-emoji.py .`: 저장소에 이모지가 0개인지 확인.

## 문서

- [WSL 명령 대응표](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## 라이선스

MIT License - Copyright (c) 2026 Hikaproj. [LICENSE](../../LICENSE) 및 [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md) 참고.
