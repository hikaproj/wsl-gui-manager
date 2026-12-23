; WSL GUI Manager - NSIS installer (fresh install / update / repair + safe uninstall)
; Copyright (c) 2026 Hikaproj - MIT License
; Build instructions (run inside the installer directory):
;   makensis -WX wsl-gui-manager.nsi
; Requires ..\dist\windows\WSL-GUI-Manager.exe and the assets under ..\assets.

Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel user

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WordFunc.nsh"
!include "nsDialogs.nsh"
!include "Sections.nsh"

!define APP_NAME "WSL GUI Manager"
!define APP_VERSION "1.1.0"
!define APP_PUBLISHER "Hikaproj"
!define APP_EXE "WSL-GUI-Manager.exe"
!define APP_ID "Hikaproj.WSLGuiManager"
!define SEC_APP 0
!define SEC_AUTOSTART 1
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_ID}"
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
!define RUN_VALUE "WSLGuiManager"
!define APPDATA_DIR "$APPDATA\WSL-GUI-Manager"
!define APPDATA_LEGACY "$APPDATA\WSLGuiManager"

Name "${APP_NAME} ${APP_VERSION}"
OutFile "..\dist\WSL-GUI-Manager-Setup-${APP_VERSION}.exe"
InstallDir "$LOCALAPPDATA\Programs\WSL GUI Manager"
InstallDirRegKey HKCU "${UNINST_KEY}" "InstallLocation"
BrandingText "${APP_PUBLISHER} - ${APP_NAME}"

VIProductVersion "1.1.0.0"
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

; Installer pages: custom mode page replaces the plain welcome page so the
; fresh install / update / repair branch is shown clearly.
Page custom ModePageCreate ModePageLeave
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

; Uninstaller pages: confirmation, optional data-removal choice, progress, finish
!insertmacro MUI_UNPAGE_CONFIRM
UninstPage custom un.DataPageCreate un.DataPageLeave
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

; ---------------------------------------------------------------------------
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

; Mode page strings (fresh / update / repair)
LangString ModePageTitle ${LANG_JAPANESE} "インストールの確認"
LangString ModePageTitle ${LANG_ENGLISH} "Confirm installation"
LangString ModePageTitle ${LANG_SIMPCHINESE} "确认安装"
LangString ModePageTitle ${LANG_TRADCHINESE} "確認安裝"
LangString ModePageTitle ${LANG_KOREAN} "설치 확인"
LangString ModePageTitle ${LANG_SPANISH} "Confirmar instalación"
LangString ModePageTitle ${LANG_FRENCH} "Confirmer l'installation"
LangString ModePageTitle ${LANG_GERMAN} "Installation bestätigen"

LangString ModePageSub ${LANG_JAPANESE} "新規インストール・更新・再インストールの内容を確認してください。"
LangString ModePageSub ${LANG_ENGLISH} "Review whether this is a fresh install, an update or a repair."
LangString ModePageSub ${LANG_SIMPCHINESE} "请确认是全新安装、更新还是修复安装。"
LangString ModePageSub ${LANG_TRADCHINESE} "請確認是全新安裝、更新還是修復安裝。"
LangString ModePageSub ${LANG_KOREAN} "새 설치, 업데이트 또는 복구 설치인지 확인하세요."
LangString ModePageSub ${LANG_SPANISH} "Revise si es una instalación nueva, una actualización o una reparación."
LangString ModePageSub ${LANG_FRENCH} "Vérifiez s'il s'agit d'une première installation, d'une mise à jour ou d'une réparation."
LangString ModePageSub ${LANG_GERMAN} "Prüfen Sie, ob es sich um eine Neuinstallation, ein Update oder eine Reparatur handelt."

LangString ModeHeadFresh ${LANG_JAPANESE} "新規インストール: v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_ENGLISH} "Fresh install: v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_SIMPCHINESE} "全新安装：v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_TRADCHINESE} "全新安裝：v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_KOREAN} "새 설치: v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_SPANISH} "Instalación nueva: v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_FRENCH} "Première installation : v${APP_VERSION}"
LangString ModeHeadFresh ${LANG_GERMAN} "Neuinstallation: v${APP_VERSION}"

LangString ModeHeadUpdate ${LANG_JAPANESE} "更新: v"
LangString ModeHeadUpdate ${LANG_ENGLISH} "Update: v"
LangString ModeHeadUpdate ${LANG_SIMPCHINESE} "更新：v"
LangString ModeHeadUpdate ${LANG_TRADCHINESE} "更新：v"
LangString ModeHeadUpdate ${LANG_KOREAN} "업데이트: v"
LangString ModeHeadUpdate ${LANG_SPANISH} "Actualización: v"
LangString ModeHeadUpdate ${LANG_FRENCH} "Mise à jour : v"
LangString ModeHeadUpdate ${LANG_GERMAN} "Update: v"

LangString ModeHeadRepair ${LANG_JAPANESE} "再インストール（修復）: v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_ENGLISH} "Reinstall (repair): v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_SIMPCHINESE} "重新安装（修复）：v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_TRADCHINESE} "重新安裝（修復）：v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_KOREAN} "다시 설치(복구): v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_SPANISH} "Reinstalación (reparar): v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_FRENCH} "Réinstallation (réparer) : v${APP_VERSION}"
LangString ModeHeadRepair ${LANG_GERMAN} "Neuinstallation (Reparatur): v${APP_VERSION}"

LangString ModeBodyFresh ${LANG_JAPANESE} "v${APP_VERSION} を新しくインストールします。スタートメニューに登録され、Windows の「インストールされているアプリ」からアンインストールできます。"
LangString ModeBodyFresh ${LANG_ENGLISH} "v${APP_VERSION} will be installed. It is added to the Start menu and can be removed from Windows Settings > Apps."
LangString ModeBodyFresh ${LANG_SIMPCHINESE} "将全新安装 v${APP_VERSION}。会添加到开始菜单，并可从 Windows 的“已安装的应用”中卸载。"
LangString ModeBodyFresh ${LANG_TRADCHINESE} "將全新安裝 v${APP_VERSION}。會新增到開始功能表，並可從 Windows 的「已安裝的應用程式」卸載。"
LangString ModeBodyFresh ${LANG_KOREAN} "v${APP_VERSION}을(를) 새로 설치합니다. 시작 메뉴에 추가되며 Windows의 '설치된 앱'에서 제거할 수 있습니다."
LangString ModeBodyFresh ${LANG_SPANISH} "Se instalará la v${APP_VERSION}. Se añade al menú Inicio y se puede quitar desde Aplicaciones instaladas de Windows."
LangString ModeBodyFresh ${LANG_FRENCH} "La v${APP_VERSION} va être installée. Elle est ajoutée au menu Démarrer et peut être désinstallée depuis Applications installées de Windows."
LangString ModeBodyFresh ${LANG_GERMAN} "v${APP_VERSION} wird neu installiert. Die App erscheint im Startmenü und kann unter Windows > Installierte Apps entfernt werden."

LangString ModeBodyUpdateA ${LANG_JAPANESE} "既存の v"
LangString ModeBodyUpdateA ${LANG_ENGLISH} "Updating from v"
LangString ModeBodyUpdateA ${LANG_SIMPCHINESE} "从 v"
LangString ModeBodyUpdateA ${LANG_TRADCHINESE} "從 v"
LangString ModeBodyUpdateA ${LANG_KOREAN} "기존 v"
LangString ModeBodyUpdateA ${LANG_SPANISH} "Actualizando desde la v"
LangString ModeBodyUpdateA ${LANG_FRENCH} "Mise à jour de la v"
LangString ModeBodyUpdateA ${LANG_GERMAN} "Update von v"

LangString ModeBodyUpdateB ${LANG_JAPANESE} " から v${APP_VERSION} へ更新します。実行中の WSL GUI Manager は安全に終了してからファイルを置き換えます。設定・ログ・テンプレートは保持されます。"
LangString ModeBodyUpdateB ${LANG_ENGLISH} " to v${APP_VERSION}. A running WSL GUI Manager is closed safely before files are replaced. Settings, logs and templates are preserved."
LangString ModeBodyUpdateB ${LANG_SIMPCHINESE} " 更新到 v${APP_VERSION}。运行中的 WSL GUI Manager 会先安全退出再替换文件。设置、日志和模板会被保留。"
LangString ModeBodyUpdateB ${LANG_TRADCHINESE} " 更新到 v${APP_VERSION}。執行中的 WSL GUI Manager 會先安全結束再取代檔案。設定、記錄與範本會被保留。"
LangString ModeBodyUpdateB ${LANG_KOREAN} "에서 v${APP_VERSION}(으)로 업데이트합니다. 실행 중인 WSL GUI Manager는 안전하게 종료한 뒤 파일을 바꿉니다. 설정, 로그, 템플릿은 유지됩니다."
LangString ModeBodyUpdateB ${LANG_SPANISH} " a la v${APP_VERSION}. El WSL GUI Manager en ejecución se cierra de forma segura antes de reemplazar los archivos. Se conservan ajustes, registros y plantillas."
LangString ModeBodyUpdateB ${LANG_FRENCH} " vers la v${APP_VERSION}. WSL GUI Manager en cours d'exécution est fermé proprement avant le remplacement des fichiers. Réglages, journaux et modèles sont conservés."
LangString ModeBodyUpdateB ${LANG_GERMAN} " auf v${APP_VERSION}. Ein laufender WSL GUI Manager wird vor dem Dateiaustausch sicher beendet. Einstellungen, Protokolle und Vorlagen bleiben erhalten."

LangString ModeBodyRepair ${LANG_JAPANESE} "同じバージョン v${APP_VERSION} が既にインストールされています。再インストール（修復）します。実行中のプロセスは安全に終了し、設定・ログ・テンプレートは保持されます。"
LangString ModeBodyRepair ${LANG_ENGLISH} "Version v${APP_VERSION} is already installed. It will be reinstalled (repaired). Running processes are closed safely and settings, logs and templates are preserved."
LangString ModeBodyRepair ${LANG_SIMPCHINESE} "已安装相同版本 v${APP_VERSION}。将重新安装（修复）。运行中的进程会先安全退出，设置、日志和模板会被保留。"
LangString ModeBodyRepair ${LANG_TRADCHINESE} "已安裝相同版本 v${APP_VERSION}。將重新安裝（修復）。執行中的處理程序會先安全結束，設定、記錄與範本會被保留。"
LangString ModeBodyRepair ${LANG_KOREAN} "같은 버전 v${APP_VERSION}이(가) 이미 설치되어 있습니다. 다시 설치(복구)합니다. 실행 중인 프로세스는 안전하게 종료되고 설정, 로그, 템플릿은 유지됩니다."
LangString ModeBodyRepair ${LANG_SPANISH} "La versión v${APP_VERSION} ya está instalada. Se reinstalará (reparará). Los procesos en ejecución se cierran de forma segura y se conservan ajustes, registros y plantillas."
LangString ModeBodyRepair ${LANG_FRENCH} "La version v${APP_VERSION} est déjà installée. Elle va être réinstallée (réparée). Les processus en cours sont fermés proprement et réglages, journaux et modèles sont conservés."
LangString ModeBodyRepair ${LANG_GERMAN} "Version v${APP_VERSION} ist bereits installiert. Sie wird neu installiert (repariert). Laufende Prozesse werden sicher beendet; Einstellungen, Protokolle und Vorlagen bleiben erhalten."

; Uninstaller data-choice page strings
LangString UnDataTitle ${LANG_JAPANESE} "アンインストール オプション"
LangString UnDataTitle ${LANG_ENGLISH} "Uninstall options"
LangString UnDataTitle ${LANG_SIMPCHINESE} "卸载选项"
LangString UnDataTitle ${LANG_TRADCHINESE} "解除安裝選項"
LangString UnDataTitle ${LANG_KOREAN} "제거 옵션"
LangString UnDataTitle ${LANG_SPANISH} "Opciones de desinstalación"
LangString UnDataTitle ${LANG_FRENCH} "Options de désinstallation"
LangString UnDataTitle ${LANG_GERMAN} "Deinstallationsoptionen"

LangString UnDataSub ${LANG_JAPANESE} "ユーザー データを残すか削除するかを選んでください。"
LangString UnDataSub ${LANG_ENGLISH} "Choose whether to keep or delete your user data."
LangString UnDataSub ${LANG_SIMPCHINESE} "请选择保留或删除用户数据。"
LangString UnDataSub ${LANG_TRADCHINESE} "請選擇保留或刪除使用者資料。"
LangString UnDataSub ${LANG_KOREAN} "사용자 데이터를 유지할지 삭제할지 선택하세요."
LangString UnDataSub ${LANG_SPANISH} "Elija si desea conservar o eliminar sus datos de usuario."
LangString UnDataSub ${LANG_FRENCH} "Choisissez de conserver ou de supprimer vos données utilisateur."
LangString UnDataSub ${LANG_GERMAN} "Wählen Sie, ob Ihre Benutzerdaten behalten oder gelöscht werden sollen."

LangString UnRemoveData ${LANG_JAPANESE} "設定とログも削除する (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_ENGLISH} "Also delete settings and logs (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_SIMPCHINESE} "同时删除设置和日志 (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_TRADCHINESE} "同時刪除設定與記錄 (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_KOREAN} "설정과 로그도 삭제 (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_SPANISH} "Eliminar también ajustes y registros (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_FRENCH} "Supprimer aussi les réglages et journaux (%APPDATA%\WSL-GUI-Manager)"
LangString UnRemoveData ${LANG_GERMAN} "Auch Einstellungen und Protokolle löschen (%APPDATA%\WSL-GUI-Manager)"

LangString UnKeepTemplates ${LANG_JAPANESE} "既定では設定・ログを保持します（テンプレート フォルダーは常に保持され、削除されません）。"
LangString UnKeepTemplates ${LANG_ENGLISH} "Settings and logs are kept by default (the templates folder is never deleted)."
LangString UnKeepTemplates ${LANG_SIMPCHINESE} "默认保留设置和日志（模板文件夹始终不会删除）。"
LangString UnKeepTemplates ${LANG_TRADCHINESE} "預設保留設定與記錄（範本資料夾永遠不會刪除）。"
LangString UnKeepTemplates ${LANG_KOREAN} "기본적으로 설정과 로그는 유지됩니다(템플릿 폴더는 항상 유지되며 삭제되지 않음)."
LangString UnKeepTemplates ${LANG_SPANISH} "Los ajustes y registros se conservan de forma predeterminada (la carpeta de plantillas nunca se elimina)."
LangString UnKeepTemplates ${LANG_FRENCH} "Les réglages et journaux sont conservés par défaut (le dossier des modèles n'est jamais supprimé)."
LangString UnKeepTemplates ${LANG_GERMAN} "Einstellungen und Protokolle bleiben standardmäßig erhalten (der Vorlagenordner wird nie gelöscht)."

; ---------------------------------------------------------------------------
; Variables
Var InstallMode       ; "fresh", "update" or "reinstall"
Var PrevVersion
Var ModeDetail
Var ModeHeading
Var PageDialog
Var DataCheckbox
Var RemoveDataFlag

; ---------------------------------------------------------------------------
; Helpers

; Stops a running WSL GUI Manager (including the tray-resident instance) safely:
; 1) graceful --quit, 2) taskkill /T (WM_CLOSE), 3) taskkill /F fallback.
Function StopRunningApp
  IfFileExists "$INSTDIR\${APP_EXE}" 0 +4
    nsExec::ExecToStack '"$INSTDIR\${APP_EXE}" --quit'
    Pop $0
    Pop $1
  Sleep 700
  nsExec::ExecToStack 'taskkill /IM ${APP_EXE} /T'
  Pop $0
  Pop $1
  Sleep 800
  nsExec::ExecToStack 'taskkill /IM ${APP_EXE} /T /F'
  Pop $0
  Pop $1
  Sleep 300
FunctionEnd

!macro _AddInstalledSize FILE
  FileOpen $9 "${FILE}" r
  FileSeek $9 0 END $8
  FileClose $9
  IntOp $R0 $R0 + $8
!macroend

; ---------------------------------------------------------------------------
Function .onInit
  SetRegView 64
  !insertmacro MUI_LANGDLL_DISPLAY

  StrCpy $PrevVersion ""
  ReadRegStr $PrevVersion HKCU "${UNINST_KEY}" "DisplayVersion"
  StrCpy $InstallMode "fresh"
  ${If} $PrevVersion != ""
    ${VersionCompare} $PrevVersion "${APP_VERSION}" $0
    ${If} $0 == 2
      StrCpy $InstallMode "update"
    ${ElseIf} $0 == 0
      StrCpy $InstallMode "reinstall"
    ${Else}
      ; existing install is newer than this package: overwrite as update
      StrCpy $InstallMode "update"
    ${EndIf}
  ${EndIf}

  ${If} $InstallMode == "update"
    StrCpy $ModeHeading "$(ModeHeadUpdate)$PrevVersion -> v${APP_VERSION}"
    StrCpy $ModeDetail "$(ModeBodyUpdateA)$PrevVersion$(ModeBodyUpdateB)"
  ${ElseIf} $InstallMode == "reinstall"
    StrCpy $ModeHeading "$(ModeHeadRepair)"
    StrCpy $ModeDetail "$(ModeBodyRepair)"
  ${Else}
    StrCpy $ModeHeading "$(ModeHeadFresh)"
    StrCpy $ModeDetail "$(ModeBodyFresh)"
  ${EndIf}

  ; Preserve the autostart choice across updates: preselect when the Run value exists.
  ReadRegStr $0 HKCU "${RUN_KEY}" "${RUN_VALUE}"
  ${If} $0 != ""
    SectionSetFlags ${SEC_AUTOSTART} ${SF_SELECTED}
  ${EndIf}
FunctionEnd

Function ModePageCreate
  !insertmacro MUI_HEADER_TEXT "$(ModePageTitle)" "$(ModePageSub)"
  nsDialogs::Create 1018
  Pop $PageDialog
  ${If} $PageDialog == error
    Abort
  ${EndIf}
  ${NSD_CreateLabel} 0 0 100% 22u "$ModeHeading"
  Pop $0
  ${NSD_CreateLabel} 0 28u 100% 90u "$ModeDetail"
  Pop $0
  nsDialogs::Show
FunctionEnd

Function ModePageLeave
FunctionEnd

Function .onInstSuccess
  ; Keep the HKCU Run entry in sync with the optional autostart component.
  ${If} ${SectionIsSelected} ${SEC_AUTOSTART}
    WriteRegStr HKCU "${RUN_KEY}" "${RUN_VALUE}" '"$INSTDIR\${APP_EXE}" --tray'
  ${Else}
    DeleteRegValue HKCU "${RUN_KEY}" "${RUN_VALUE}"
  ${EndIf}
FunctionEnd

; ---------------------------------------------------------------------------
Section "!$(SecAppName)" SecApp
  SectionIn RO
  Call StopRunningApp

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

  ; Measure the actual installed size (bytes -> KB) for EstimatedSize.
  StrCpy $R0 0
  !insertmacro _AddInstalledSize "$INSTDIR\${APP_EXE}"
  !insertmacro _AddInstalledSize "$INSTDIR\LICENSE"
  !insertmacro _AddInstalledSize "$INSTDIR\README.md"
  !insertmacro _AddInstalledSize "$INSTDIR\THIRD-PARTY-NOTICES.md"
  !insertmacro _AddInstalledSize "$INSTDIR\CHANGELOG.md"
  !insertmacro _AddInstalledSize "$INSTDIR\Uninstall.exe"
  IntOp $R0 $R0 / 1024
  ${If} $R0 < 1
    StrCpy $R0 1
  ${EndIf}

  WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "${APP_PUBLISHER}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE},0"
  WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegStr HKCU "${UNINST_KEY}" "URLInfoAbout" "https://github.com/hikaproj/wsl-gui-manager"
  WriteRegStr HKCU "${UNINST_KEY}" "HelpLink" "https://github.com/hikaproj/wsl-gui-manager"
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "EstimatedSize" $R0
SectionEnd

Section /o "$(SecAutoName)" SecAutostart
  WriteRegStr HKCU "${RUN_KEY}" "${RUN_VALUE}" '"$INSTDIR\${APP_EXE}" --tray'
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_APP} "$(SecAppDesc)"
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_AUTOSTART} "$(SecAutoDesc)"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; ---------------------------------------------------------------------------
; Uninstaller

Function un.StopRunningApp
  IfFileExists "$INSTDIR\${APP_EXE}" 0 +4
    nsExec::ExecToStack '"$INSTDIR\${APP_EXE}" --quit'
    Pop $0
    Pop $1
  Sleep 700
  nsExec::ExecToStack 'taskkill /IM ${APP_EXE} /T'
  Pop $0
  Pop $1
  Sleep 800
  nsExec::ExecToStack 'taskkill /IM ${APP_EXE} /T /F'
  Pop $0
  Pop $1
  Sleep 300
FunctionEnd

Function un.onInit
  SetRegView 64
  StrCpy $RemoveDataFlag "0"
  ReadRegStr $0 HKCU "${UNINST_KEY}" "DisplayVersion"
  ${If} $0 != ""
    StrCpy $PrevVersion $0
  ${EndIf}
FunctionEnd

Function un.DataPageCreate
  !insertmacro MUI_HEADER_TEXT "$(UnDataTitle)" "$(UnDataSub)"
  nsDialogs::Create 1018
  Pop $PageDialog
  ${If} $PageDialog == error
    Abort
  ${EndIf}
  ${NSD_CreateCheckbox} 0 0 100% 20u "$(UnRemoveData)"
  Pop $DataCheckbox
  ${NSD_CreateLabel} 0 34u 100% 50u "$(UnKeepTemplates)"
  Pop $0
  nsDialogs::Show
FunctionEnd

Function un.DataPageLeave
  ${NSD_GetState} $DataCheckbox $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $RemoveDataFlag "1"
  ${Else}
    StrCpy $RemoveDataFlag "0"
  ${EndIf}
FunctionEnd

Section "Uninstall"
  Call un.StopRunningApp
  DeleteRegValue HKCU "${RUN_KEY}" "${RUN_VALUE}"
  DeleteRegKey HKCU "${UNINST_KEY}"
  Delete "$SMPROGRAMS\WSL GUI Manager\WSL GUI Manager.lnk"
  Delete "$SMPROGRAMS\WSL GUI Manager\Uninstall.lnk"
  RMDir "$SMPROGRAMS\WSL GUI Manager"
  Delete "$INSTDIR\${APP_EXE}"
  Delete "$INSTDIR\LICENSE"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\THIRD-PARTY-NOTICES.md"
  Delete "$INSTDIR\CHANGELOG.md"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  ${If} $RemoveDataFlag == "1"
    ; User explicitly chose to delete settings and logs. Templates are kept.
    RMDir /r "${APPDATA_DIR}"
    RMDir /r "${APPDATA_LEGACY}"
  ${EndIf}
SectionEnd
