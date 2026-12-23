# WSL GUI Manager (Español)

Aplicación de escritorio nativa y ligera para Windows que gestiona WSL2. Escrita solo en C++17 y la API Win32 (sin Electron, WebView2, Qt ni .NET).

- Autor: Hikaproj
- Versión: 1.1.2
- Licencia: MIT License
- Idiomas: 日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

## Novedades de la v1.1.0
- v1.1.2: los botones, las casillas y la lista del panel usan ahora controles nativos estándar de Windows con diseño basado en métricas de fuente, corrigiendo botones negros, texto y números cortados e iconos deformados; la barra lateral usa navegación de texto limpia y el icono real app.ico.
- Corrección v1.1.1: se corrigió que el instalador y el desinstalador se quedaran colgados al 0% al actualizar desde la v1.0.0. `--quit` solo se envía a v1.1.0 o posterior, todas las órdenes de detención de procesos tienen un tiempo límite de 4 segundos y cada paso registra su progreso en el registro.
- Renovación completa de la interfaz con Fluent Design: barra lateral con iconos vectoriales, cabecera de página, tarjetas redondeadas, tarjetas KPI y filas de tarjetas de distribuciones, interruptores animados y botones Fluent personalizados.
- Tema claro / oscuro que sigue a Windows automáticamente o se fija en Sistema / Claro / Oscuro desde Ajustes, el botón de tema de la barra lateral y el menú de la bandeja; barra de título oscura DWM, esquinas redondeadas y solicitud de Mica en Windows 11, color de acento del sistema.
- Panel acoplado y plegable de vista previa de comandos y registro (barra de progreso y píldora de código de salida con color); barras de desplazamiento finas.
- El instalador distingue instalación nueva / actualización (vX.Y.Z -> v1.1.0) / reinstalación (reparación), cierra la app en ejecución de forma segura (`--quit` -> `taskkill /T` -> `/F`) y conserva ajustes y plantillas; el desinstalador permite eliminar ajustes y registros (por defecto se conservan).
- Recursos y scripts de empaquetado MSIX; un .msix sin firmar debe firmarse (autofirmado y de confianza, o Store) antes de instalarse.
- Nueva opción `--quit`. La configuración se guarda en `%APPDATA%\WSL-GUI-Manager\settings.ini` (la de v1.0.0 se importa automáticamente al iniciar).

## Funciones

- **Panel principal**: distribuciones instaladas con estado, versión de WSL, marca de predeterminada, ubicación del VHDX y tamaño en disco; búsqueda en vivo; Iniciar / Detener (`--terminate`) / Reiniciar / Apagar todo (`--shutdown`) / Establecer como predeterminada (`--set-default`) / Mover (`--manage --move`) / Anular registro (`--unregister`) / Cambiar versión de WSL (`--set-version`); diálogo Abrir terminal (aplicación de terminal, `--user`, `--cd`, `--shell-type`, `--exec`, `--system`) y apertura de `\\wsl.localhost\<Distro>` en el Explorador.
- **Instalar**: lista `wsl --list --online` con búsqueda y todas las opciones de `wsl --install` (`--distribution`, `--name`, `--location`, `--from-file`, `--version`, `--vhd-size`, `--fixed-vhd`, `--web-download`, `--no-launch`, `--no-distribution`, `--enable-wsl1`, `--inbox`, además del `--install` básico para equipos sin WSL). La vista previa del comando se actualiza en vivo; se puede copiar o ejecutar.
- **Importar / Exportar / Gestionar**: `--export` (tar o `--vhd`), `--import` (`--vhd`, `--version`), `--import-in-place` y `--manage` (`--move`, `--set-sparse`, `--set-default-user`, `--resize`). Incluye un asistente de compactación de VHDX que genera un script de PowerShell elevado (`Optimize-VHD -Mode Full`, o `diskpart compact vdisk` como alternativa).
- **Plantillas**: examinar, buscar, añadir copiando o registrar por referencia y eliminar plantillas descargadas (`.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.txz`, `.tar.zst`, `.wsl`, `.vhdx`). Usar una plantilla rellena automáticamente la pantalla de Importar o Instalar.
- **Montar disco / VHD**: todas las opciones de `wsl --mount` (`--vhd`, `--bare`, `--type`, `--options`, `--partition`, `--name`), `wsl --unmount` (ruta concreta o todo) y listado de discos físicos.
- **Editor de configuración**: edición por formulario de las 42 claves de `.wslconfig` (`[wsl2]`, `[general]`, `[experimental]`) y las 19 claves de `wsl.conf` (`[automount]`, `[network]`, `[interop]`, `[user]`, `[boot]`, `[gpu]`, `[time]`) con descripciones en 8 idiomas, validación, valores predeterminados, avisos de Windows 11, vista previa del archivo sin procesar y copia `.bak` antes de guardar. Se conservan los comentarios y las claves desconocidas.
- **Sistema**: `wsl --status`, `--version`, `--help`, `--update` (`--pre-release`, `--web-download`), `--set-default-version`, `--shutdown`, `--system`, `--debug-shell`, `hostname -I` y un ejecutor de comandos para argumentos arbitrarios de `wsl.exe`.
- **Configuración de la aplicación y área de notificación (bandeja)**:
  - Cambio inmediato del idioma de la interfaz (8 idiomas).
  - Carpeta de plantillas, ubicación de instalación predeterminada y aplicación de terminal.
  - Residencia en la bandeja mediante `Shell_NotifyIconW`: al cerrar (X) o minimizar la ventana permanece en la bandeja (activado por defecto, configurable), con un globo informativo discreto una vez por sesión.
  - Clic izquierdo o doble clic en el icono de la bandeja restaura la ventana.
  - Menú contextual nativo localizado: Abrir ventana, submenú por distribución (Abrir terminal, Iniciar, Detener, Abrir en el Explorador), Apagar todo, Plantillas, Configuración y Salir.
  - Insignia de estado en el icono: verde si hay alguna distribución en ejecución, gris si todas están detenidas.
  - Restauración automática del icono tras reiniciar el Explorador (`TaskbarCreated`).
  - **Inicio con Windows**: escribe `"WSL GUI Manager.exe" --tray` en `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (sin permisos de administrador), configurable en la pantalla de Configuración y como componente del instalador.
  - **Instancia única** mediante el mutex `Local\WSLGuiManager.SingleInstance`; un segundo inicio restaura la ventana existente (sale silenciosamente con `--tray`).
  - Reconocimiento de DPI Per-Monitor V2.

## Línea de comandos

| Argumento | Descripción |
| --- | --- |
| `--tray` | Iniciar oculto en el área de notificación |
| `--minimized` | Iniciar minimizado en la bandeja |
| `--distro <nombre>` | Preseleccionar una distribución al iniciar |
| `--version` | Mostrar versión |
| `--help` | Mostrar uso |

## Iconos

`assets/app-icon.svg` es el diseño vectorial original (baldosa de pizarra redondeada, cuadrícula de plano, indicador de terminal `>_`, arco con degradado que representa la conexión de WSL2 y paneles de ventana superpuestos). `scripts/make-icon.py` genera con suavizado los tamaños 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px en `assets/app.ico` (ARGB de 32 bits, 256 px comprimido en PNG) y las variantes de bandeja `assets/tray-running.ico` y `assets/tray-stopped.ico` (16 / 20 / 24 / 32 / 48 px).

## Compilación y pruebas

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh`: compilación cruzada con MinGW-w64.
- `scripts/test-linux.sh`: pruebas unitarias del núcleo (384 comprobaciones: generación y entrecomillado de comandos, análisis UTF-16LE/UTF-8, ida y vuelta y validación de INI, almacén de plantillas, ajustes, modelo de bandeja y argumentos, integridad de 349 claves / 2,792 celdas en 8 idiomas y cero emoji).
- `python3 scripts/check-emoji.py .`: verifica cero emoji en el repositorio.

## Documentación

- [Cobertura de comandos WSL](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## Licencia

MIT License - Copyright (c) 2026 Hikaproj. Véase [LICENSE](../../LICENSE) y [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md).
