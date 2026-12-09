#!/bin/sh
# Cross-builds build/PhosphorSaver.scr (64-bit Windows) with mingw-w64.
#   macOS:  brew install mingw-w64        Debian/Ubuntu:  sudo apt install mingw-w64
# On Windows itself, run the same two commands from an MSYS2 MinGW64 shell.
set -e
cd "$(dirname "$0")/.."
command -v node >/dev/null 2>&1 && [ -f ../phosphor-saver.html ] && node tools/export.js
P=${MINGW_PREFIX:-x86_64-w64-mingw32}
mkdir -p build
$P-windres windows/phosphor.rc -O coff -o build/phosphor_res.o
$P-gcc -std=c99 -O2 -Wall -mwindows -static windows/phosphor_scr.c core/phosphor.c build/phosphor_res.o \
  -lopengl32 -lgdi32 -luser32 -o build/PhosphorSaver.scr
$P-strip build/PhosphorSaver.scr
echo "built build/PhosphorSaver.scr"
