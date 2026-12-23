#!/usr/bin/env bash
# Build WSL GUI Manager for Windows with a MinGW-w64 compatible C++ compiler.
# Usage: scripts/build-windows.sh [output-dir]
# Environment variables:
#   MINGW_PREFIX  compiler prefix (default x86_64-w64-mingw32-)
#   CXX, WINDRES  tool overrides (e.g. clang++)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${1:-$ROOT/build/windows}"
PREFIX="${MINGW_PREFIX:-x86_64-w64-mingw32-}"
CXX_BIN="${CXX:-${PREFIX}g++}"
WINDRES_BIN="${WINDRES:-${PREFIX}windres}"

mkdir -p "$OUT/obj"

CORE_SOURCES=(
  "$ROOT/src/core/text_codec.cpp"
  "$ROOT/src/core/wsl_commands.cpp"
  "$ROOT/src/core/wsl_parser.cpp"
  "$ROOT/src/core/config_ini.cpp"
  "$ROOT/src/core/template_store.cpp"
  "$ROOT/src/core/app_settings.cpp"
  "$ROOT/src/core/tray_model.cpp"
  "$ROOT/src/core/i18n.cpp"
  "$ROOT/src/core/process_runner.cpp"
  "$ROOT/src/core/theme.cpp"
  "$ROOT/src/core/ui_layout.cpp"
)
UI_SOURCES=(
  "$ROOT/src/ui/fluent.cpp"
  "$ROOT/src/ui/ui_util.cpp"
  "$ROOT/src/ui/main.cpp"
  "$ROOT/src/ui/dialogs.cpp"
  "$ROOT/src/ui/page_dashboard.cpp"
  "$ROOT/src/ui/page_install.cpp"
  "$ROOT/src/ui/page_transfer.cpp"
  "$ROOT/src/ui/page_templates.cpp"
  "$ROOT/src/ui/page_mount.cpp"
  "$ROOT/src/ui/page_config.cpp"
  "$ROOT/src/ui/page_system.cpp"
  "$ROOT/src/ui/page_settings.cpp"
)

COMMON_CXXFLAGS=(
  -std=c++17 -O2 -DNDEBUG -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00
  -Wall -Wextra -Wno-unused-parameter
  -I"$ROOT/src" -I"$ROOT/src/core" -I"$ROOT/src/ui" -I"$ROOT/src/resources"
)

echo "== Compiling resources"
"$WINDRES_BIN" -I"$ROOT" -I"$ROOT/src/resources" "$ROOT/src/resources/app.rc" -O coff -o "$OUT/obj/app_res.o"

echo "== Compiling C++ sources with $CXX_BIN"
OBJS=()
for src in "${CORE_SOURCES[@]}" "${UI_SOURCES[@]}"; do
  base="$(basename "$src" .cpp)"
  obj="$OUT/obj/$base.o"
  "$CXX_BIN" "${COMMON_CXXFLAGS[@]}" -c "$src" -o "$obj"
  OBJS+=("$obj")
done

echo "== Linking"
"$CXX_BIN" -municode -mwindows -static -static-libgcc -static-libstdc++ \
  "${OBJS[@]}" "$OUT/obj/app_res.o" -o "$OUT/WSL-GUI-Manager.exe" \
  -lcomctl32 -lshell32 -lshlwapi -ladvapi32 -lole32 -loleaut32 -luuid -lcomdlg32 -lgdi32 -luser32 -lgdiplus -ldwmapi -luxtheme
"$PREFIX"strip "$OUT/WSL-GUI-Manager.exe" 2>/dev/null || true
ls -la "$OUT/WSL-GUI-Manager.exe"
