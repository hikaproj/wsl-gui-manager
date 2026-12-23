# WSL GUI Manager (Deutsch)

Leichte native Windows-Desktopanwendung zur Verwaltung von WSL2. Nur C++17 und Win32-API (kein Electron, WebView2, Qt oder .NET).

- Herausgeber: Hikaproj
- Version: 1.1.2
- Lizenz: MIT License
- Sprachen: 日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

## Neu in v1.1.0
- v1.1.2: Schaltflächen, Kontrollkästchen und die Dashboard-Liste verwenden jetzt standardmäßige native Windows-Steuerelemente mit schriftmetrikbasiertem Layout; schwarze Schaltflächen, abgeschnittene Texte/Zahlen und verzerrte Icons sind behoben. Die Seitenleiste nutzt eine klare Textnavigation und das echte app.ico-Symbol.
- v1.1.1 Hotfix: Alle Installations- und Deinstallationsschritte schreiben jetzt ihren Fortschritt ins Protokoll; `--quit` wird nur noch an v1.1.0 oder neuer gesendet und alle Prozess-Stopp-Befehle haben ein Zeitlimit von 4 Sekunden, sodass der Installer beim Update von v1.0.0 nicht mehr hängen bleibt.
- Vollständig neues Fluent-Design: Seitenleiste mit Vektor-Icons, Seitenkopf, abgerundete Karten, KPI-Karten und Distributionskarten, animierte Schalter und eigene Fluent-Schaltflächen.
- Helles / dunkles Design folgt Windows automatisch oder manuell (System / Hell / Dunkel) in Einstellungen, Seitenleisten-Schaltfläche und Infobereichsmenü; dunkle DWM-Titelleiste, abgerundete Ecken und Mica-Anfrage unter Windows 11, Systemakzentfarbe.
- Einklappbares Dock für Befehlsvorschau und Protokoll (Fortschrittsbalken, farbige Exit-Code-Pille), schmale Bildlaufleisten.
- Der Installer erkennt Neuinstallation / Update (vX.Y.Z -> v1.1.0) / Neuinstallation (Reparatur), beendet eine laufende Instanz sicher (`--quit` -> `taskkill /T` -> `/F`) und behält Einstellungen und Vorlagen; der Deinstaller kann Einstellungen und Protokolle optional löschen (Standard: behalten).
- MSIX-Paketressourcen und Skripte; unsignierte .msix müssen vor der Installation signiert werden (selbstsigniert und vertrauenswürdig oder Store).
- Neue Option `--quit`. Einstellungen liegen nun in `%APPDATA%\WSL-GUI-Manager\settings.ini` (die v1.0.0-Datei wird beim ersten Start automatisch übernommen).

## Funktionen

- **Übersicht**: installierte Distributionen mit Status, WSL-Version, Standard-Markierung, VHDX-Speicherort und Datenträgergröße; Live-Suche; Starten / Beenden (`--terminate`) / Neu starten / Alle beenden (`--shutdown`) / Als Standard festlegen (`--set-default`) / Verschieben (`--manage --move`) / Abmelden (`--unregister`) / WSL-Version ändern (`--set-version`); Dialog Terminal öffnen (Terminalanwendung, `--user`, `--cd`, `--shell-type`, `--exec`, `--system`) und Öffnen von `\\wsl.localhost\<Distribution>` im Explorer.
- **Installieren**: durchsuchbare Liste `wsl --list --online` und alle Optionen von `wsl --install` (`--distribution`, `--name`, `--location`, `--from-file`, `--version`, `--vhd-size`, `--fixed-vhd`, `--web-download`, `--no-launch`, `--no-distribution`, `--enable-wsl1`, `--inbox` sowie das einfache `--install` für Systeme ohne WSL). Die Befehlsvorschau aktualisiert sich live; kopieren oder ausführen.
- **Importieren / Exportieren / Verwalten**: `--export` (tar oder `--vhd`), `--import` (`--vhd`, `--version`), `--import-in-place` und `--manage` (`--move`, `--set-sparse`, `--set-default-user`, `--resize`). Enthält einen VHDX-Komprimierungshelfer, der ein PowerShell-Skript für erhöhte Rechte erzeugt (`Optimize-VHD -Mode Full`, alternativ `diskpart compact vdisk`) und per UAC startet.
- **Vorlagen**: heruntergeladene Vorlagen (`.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.txz`, `.tar.zst`, `.wsl`, `.vhdx`) anzeigen, suchen, per Kopie hinzufügen oder als Verweis registrieren und löschen. Mit „Diese Vorlage verwenden“ wird der Import- oder Installationsbereich vorausgefüllt.
- **Datenträger / VHD einbinden**: alle Optionen von `wsl --mount` (`--vhd`, `--bare`, `--type`, `--options`, `--partition`, `--name`), `wsl --unmount` (Pfad oder alles) und Auflistung physischer Datenträger.
- **Konfigurationseditor**: formularbasierte Bearbeitung aller 42 Schlüssel von `.wslconfig` (`[wsl2]`, `[general]`, `[experimental]`) und 19 Schlüssel von `wsl.conf` (`[automount]`, `[network]`, `[interop]`, `[user]`, `[boot]`, `[gpu]`, `[time]`) mit Beschreibungen in 8 Sprachen, Validierung, Standardwerten, Windows-11-Hinweisen, Rohdateivorschau und `.bak`-Sicherung vor dem Speichern. Kommentare und unbekannte Schlüssel bleiben erhalten.
- **System**: `wsl --status`, `--version`, `--help`, `--update` (`--pre-release`, `--web-download`), `--set-default-version`, `--shutdown`, `--system`, `--debug-shell`, `hostname -I` und ein Befehlsläufer für beliebige `wsl.exe`-Argumente.
- **Anwendungseinstellungen und Infobereich (Tray)**:
  - Sofortiger Sprachwechsel (8 Sprachen).
  - Vorlagenordner, Standard-Installationsort und Terminalanwendung.
  - Tray-Aufenthalt über `Shell_NotifyIconW`: Schließen (X) oder Minimieren lässt die App im Infobereich (standardmäßig aktiv, umschaltbar), mit einer dezenten Sprechblase einmal pro Sitzung.
  - Linksklick / Doppelklick auf das Symbol stellt das Fenster wieder her.
  - Lokalisiertes Kontextmenü: Fenster öffnen, Untermenü je Distribution (Terminal öffnen, Starten, Beenden, Im Explorer öffnen), Alle beenden, Vorlagen, Einstellungen, Beenden.
  - Statusabzeichen am Symbol: grün bei laufender Distribution, grau wenn alle beendet sind.
  - Symbol wird nach einem Explorer-Neustart automatisch wiederhergestellt (`TaskbarCreated`).
  - **Mit Windows starten**: schreibt `"WSL GUI Manager.exe" --tray` in `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (keine Administratorrechte nötig), einstellbar in den Einstellungen und als Installationskomponente.
  - **Einzelinstanz** über den Mutex `Local\WSLGuiManager.SingleInstance`; ein zweiter Start holt das vorhandene Fenster nach vorn (bei `--tray` wird still beendet).
  - Per-Monitor-V2-DPI-Unterstützung.

## Kommandozeile

| Argument | Beschreibung |
| --- | --- |
| `--tray` | Versteckt im Infobereich starten |
| `--minimized` | Minimiert im Tray starten |
| `--distro <Name>` | Distribution beim Start vorauswählen |
| `--version` | Version anzeigen |
| `--help` | Verwendung anzeigen |

## Symbole

`assets/app-icon.svg` ist das eigene Vektordesign (abgerundete Schieferfliese, Blaupausenraster, Terminalaufforderung `>_`, Farbverlauf-Bogen für WSL2-Verbindungen und überlappende Fensterbereiche). `scripts/make-icon.py` rendert mit Kantenglättung die Größen 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px in `assets/app.ico` (32-Bit-ARGB, 256 px PNG-komprimiert) sowie die Tray-Varianten `assets/tray-running.ico` und `assets/tray-stopped.ico` (16 / 20 / 24 / 32 / 48 px).

## Bauen und testen

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh`: Kreuzkompilierung mit MinGW-w64.
- `scripts/test-linux.sh`: Unit-Tests des Kerns (384 Prüfungen: Befehlserzeugung und Quoting, UTF-16LE/UTF-8-Analyse, INI-Roundtrip und Validierung, Vorlagenspeicher, Einstellungen, Tray-Modell und Argumentanalyse, Vollständigkeit von 349 Schlüsseln / 2,792 Zellen in 8 Sprachen und null Emoji).
- `python3 scripts/check-emoji.py .`: prüft null Emoji im Repository.

## Dokumentation

- [WSL-Befehlsabdeckung](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## Lizenz

MIT License - Copyright (c) 2026 Hikaproj. Siehe [LICENSE](../../LICENSE) und [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md).
