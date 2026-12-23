#!/usr/bin/env bash
# Build and run the portable core unit tests on Linux.
# Uses g++/clang++ when available, otherwise falls back to Zig's bundled clang (zig c++).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${1:-$ROOT/build/tests}"
mkdir -p "$OUT"

SOURCES=(
  "$ROOT/tests/test_main.cpp"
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

if [ -n "${ZIG:-}" ] && [ -x "$ZIG" ]; then
  CXX_CMD=("$ZIG" c++)
elif command -v g++ >/dev/null 2>&1; then
  CXX_CMD=(g++)
elif command -v clang++ >/dev/null 2>&1; then
  CXX_CMD=(clang++)
else
  echo "No C++ compiler found. Set ZIG=/path/to/zig or install g++." >&2
  exit 1
fi

"${CXX_CMD[@]}" -std=c++17 -O1 -Wall -Wextra \
  -I"$ROOT/src" -I"$ROOT/src/core" \
  "${SOURCES[@]}" -o "$OUT/wslgm_tests"
"$OUT/wslgm_tests"
