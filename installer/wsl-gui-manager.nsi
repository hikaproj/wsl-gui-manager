; WSL GUI Manager - NSIS installer
; Copyright (c) 2026 Hikaproj - MIT License
; Build instructions (run inside the installer directory):
;   makensis -WX wsl-gui-manager.nsi
; Requires ..\dist\windows\WSL-GUI-Manager.exe and the assets under ..\assets.

Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel user

!include "MUI2.nsh"
!include "LogicLib.nsh"

!define APP_NAME "WSL GUI Manager"
!define APP_VERSION "1.0.0"
!define APP_PUBLISHER "Hikaproj"
!define APP_EXE "WSL-GUI-Manager.exe"
!define APP_ID "Hikaproj.WSLGuiManager"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_ID}"
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
!define RUN_VALUE "WSLGuiManager"

Name "${APP_NAME} ${APP_VERSION}"
OutFile "..\dist\WSL-GUI-Manager-Setup-${APP_VERSION}.exe"
InstallDir "$LOCALAPPDATA\Programs\WSL GUI Manager"
InstallDirRegKey HKCU "${UNINST_KEY}" "InstallLocation"
BrandingText "${APP_PUBLISHER} - ${APP_NAME}"

VIProductVersion "1.0.0.0"
VIAddVersionKey "ProductName" "${APP_NAME}"
VIAddVersionKey "CompanyName" "${APP_PUBLISHER}"
VIAddVersionKey "FileDescription" "${APP_NAME} Setup"
VIAddVersionKey "FileVersion" "${APP_VERSION}.0"
VIAddVersionKey "ProductVersion" "${APP_VERSION}"
VIAddVersionKey "LegalCopyright" "Copyright (c) 2026 Hikaproj"
VIAddVersionKey "Comments" "MIT License"

!define MUI_ICON "..\assets\app.ico"
!define MUI_UNICON "..\assets\app.ico"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_SMALLDESC

!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "$(LaunchAppText)"
!define MUI_FINISHPAGE_LINK "https://github.com/hikaproj/wsl-gui-manager"
!define MUI_FINISHPAGE_LINK_LOCATION "https://github.com/hikaproj/wsl-gui-manager"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

!insertmacro MUI_LANGUAGE "Japanese"
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"
!insertmacro MUI_LANGUAGE "TradChinese"
!insertmacro MUI_LANGUAGE "Korean"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "German"

; Localized strings
LangString LaunchAppText ${LANG_JAPANESE} "WSL GUI Manager を起動する"
LangString LaunchAppText ${LANG_ENGLISH} "Launch WSL GUI Manager"
LangString LaunchAppText ${LANG_SIMPCHINESE} "启动 WSL GUI Manager"
LangString LaunchAppText ${LANG_TRADCHINESE} "啟動 WSL GUI Manager"
LangString LaunchAppText ${LANG_KOREAN} "WSL GUI Manager 실행"
LangString LaunchAppText ${LANG_SPANISH} "Iniciar WSL GUI Manager"
LangString LaunchAppText ${LANG_FRENCH} "Lancer WSL GUI Manager"
LangString LaunchAppText ${LANG_GERMAN} "WSL GUI Manager starten"

LangString SecAppName ${LANG_JAPANESE} "WSL GUI Manager (必須)"
LangString SecAppName ${LANG_ENGLISH} "WSL GUI Manager (required)"
LangString SecAppName ${LANG_SIMPCHINESE} "WSL GUI Manager (必需)"
LangString SecAppName ${LANG_TRADCHINESE} "WSL GUI Manager (必要)"
LangString SecAppName ${LANG_KOREAN} "WSL GUI Manager (필수)"
LangString SecAppName ${LANG_SPANISH} "WSL GUI Manager (obligatorio)"
LangString SecAppName ${LANG_FRENCH} "WSL GUI Manager (requis)"
LangString SecAppName ${LANG_GERMAN} "WSL GUI Manager (erforderlich)"

LangString SecAppDesc ${LANG_JAPANESE} "軽量なネイティブ WSL2 管理アプリとアンインストーラーをインストールします。"
LangString SecAppDesc ${LANG_ENGLISH} "Installs the lightweight native WSL2 manager and its uninstaller."
LangString SecAppDesc ${LANG_SIMPCHINESE} "安装轻量级原生 WSL2 管理器和卸载程序。"
LangString SecAppDesc ${LANG_TRADCHINESE} "安裝輕量級原生 WSL2 管理程式與解除安裝程式。"
LangString SecAppDesc ${LANG_KOREAN} "가벼운 네이티브 WSL2 관리 도구와 제거 프로그램을 설치합니다."
LangString SecAppDesc ${LANG_SPANISH} "Instala el gestor nativo ligero de WSL2 y su desinstalador."
LangString SecAppDesc ${LANG_FRENCH} "Installe le gestionnaire natif léger pour WSL2 et son désinstalleur."
LangString SecAppDesc ${LANG_GERMAN} "Installiert den leichten nativen WSL2-Manager und den Deinstaller."

LangString SecAutoName ${LANG_JAPANESE} "Windows ログオン時に通知領域へ常駐起動 (--tray)"
LangString SecAutoName ${LANG_ENGLISH} "Start in the notification area at Windows logon (--tray)"
LangString SecAutoName ${LANG_SIMPCHINESE} "登录 Windows 时在通知区域启动 (--tray)"
LangString SecAutoName ${LANG_TRADCHINESE} "登入 Windows 時在通知區域啟動 (--tray)"
LangString SecAutoName ${LANG_KOREAN} "Windows 로그온 시 알림 영역에서 시작 (--tray)"
LangString SecAutoName ${LANG_SPANISH} "Iniciar en el área de notificación al iniciar Windows (--tray)"
LangString SecAutoName ${LANG_FRENCH} "Démarrer dans la zone de notification à l'ouverture de Windows (--tray)"
LangString SecAutoName ${LANG_GERMAN} "Bei Windows-Anmeldung im Infobereich starten (--tray)"

LangString SecAutoDesc ${LANG_JAPANESE} "HKCU の Run キーに --tray 付きで登録します（管理者権限不要）。"
LangString SecAutoDesc ${LANG_ENGLISH} "Adds an HKCU Run entry with --tray (no administrator rights needed)."
LangString SecAutoDesc ${LANG_SIMPCHINESE} "在 HKCU 的 Run 键中添加带 --tray 的启动项（无需管理员权限）。"
LangString SecAutoDesc ${LANG_TRADCHINESE} "在 HKCU 的 Run 機碼加入含 --tray 的啟動項目（不需系統管理員權限）。"
LangString SecAutoDesc ${LANG_KOREAN} "HKCU Run 키에 --tray와 함께 등록합니다(관리자 권한 불필요)."
LangString SecAutoDesc ${LANG_SPANISH} "Añade una entrada Run en HKCU con --tray (sin permisos de administrador)."
LangString SecAutoDesc ${LANG_FRENCH} "Ajoute une entrée Run dans HKCU avec --tray (sans droits d'administrateur)."
LangString SecAutoDesc ${LANG_GERMAN} "Trägt einen HKCU-Run-Eintrag mit --tray ein (keine Administratorrechte nötig)."

LangString UninstallConfirmText ${LANG_JAPANESE} "${APP_NAME} をアンインストールしますか？"
LangString UninstallConfirmText ${LANG_ENGLISH} "Remove ${APP_NAME} from your computer?"
LangString UninstallConfirmText ${LANG_SIMPCHINESE} "要从计算机中移除 ${APP_NAME} 吗？"
LangString UninstallConfirmText ${LANG_TRADCHINESE} "要從電腦中移除 ${APP_NAME} 嗎？"
LangString UninstallConfirmText ${LANG_KOREAN} "컴퓨터에서 ${APP_NAME}을(를) 제거할까요?"
LangString UninstallConfirmText ${LANG_SPANISH} "¿Quitar ${APP_NAME} del equipo?"
LangString UninstallConfirmText ${LANG_FRENCH} "Supprimer ${APP_NAME} de cet ordinateur ?"
LangString UninstallConfirmText ${LANG_GERMAN} "${APP_NAME} vom Computer entfernen?"

LangString UninstallDoneText ${LANG_JAPANESE} "${APP_NAME} をアンインストールしました。"
LangString UninstallDoneText ${LANG_ENGLISH} "${APP_NAME} has been removed."
LangString UninstallDoneText ${LANG_SIMPCHINESE} "${APP_NAME} 已被移除。"
LangString UninstallDoneText ${LANG_TRADCHINESE} "${APP_NAME} 已移除。"
LangString UninstallDoneText ${LANG_KOREAN} "${APP_NAME}이(가) 제거되었습니다."
LangString UninstallDoneText ${LANG_SPANISH} "${APP_NAME} se ha quitado."
LangString UninstallDoneText ${LANG_FRENCH} "${APP_NAME} a été supprimé."
LangString UninstallDoneText ${LANG_GERMAN} "${APP_NAME} wurde entfernt."

Function .onInit
  !insertmacro MUI_LANGDLL_DISPLAY
FunctionEnd

Section "!$(SecAppName)" SecApp
  SectionIn RO
  SetOutPath "$INSTDIR"
  SetOverwrite on
  File "..\dist\windows\WSL-GUI-Manager.exe"
  File "..\LICENSE"
  File "..\README.md"
  File "..\THIRD-PARTY-NOTICES.md"
  File "..\CHANGELOG.md"

  CreateDirectory "$SMPROGRAMS\WSL GUI Manager"
  CreateShortCut "$SMPROGRAMS\WSL GUI Manager\WSL GUI Manager.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0
  CreateShortCut "$SMPROGRAMS\WSL GUI Manager\Uninstall.lnk" "$INSTDIR\Uninstall.exe"

  WriteUninstaller "$INSTDIR\Uninstall.exe"

  WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "${APP_PUBLISHER}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
  WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${UNINST_KEY}" "URLInfoAbout" "https://github.com/hikaproj/wsl-gui-manager"
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "EstimatedSize" 2048
SectionEnd

Section /o "$(SecAutoName)" SecAutostart
  WriteRegStr HKCU "${RUN_KEY}" "${RUN_VALUE}" '"$INSTDIR\${APP_EXE}" --tray'
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} "$(SecAppDesc)"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecAutostart} "$(SecAutoDesc)"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  DeleteRegValue HKCU "${RUN_KEY}" "${RUN_VALUE}"
  DeleteRegKey HKCU "${UNINST_KEY}"
  Delete "$SMPROGRAMS\WSL GUI Manager\WSL GUI Manager.lnk"
  Delete "$SMPROGRAMS\WSL GUI Manager\Uninstall.lnk"
  RMDir "$SMPROGRAMS\WSL GUI Manager"
  Delete "$INSTDIR\WSL-GUI-Manager.exe"
  Delete "$INSTDIR\Uninstall.exe"
  Delete "$INSTDIR\LICENSE"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\THIRD-PARTY-NOTICES.md"
  Delete "$INSTDIR\CHANGELOG.md"
  RMDir "$INSTDIR"
SectionEnd
