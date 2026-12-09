#!/bin/sh
# Builds build/PhosphorSaver.saver (universal: Apple silicon + Intel, macOS 10.15 or later).
# Needs only the Xcode command line tools.
set -e
cd "$(dirname "$0")/.."
command -v node >/dev/null 2>&1 && [ -f ../phosphor-saver.html ] && node tools/export.js
OUT=build/PhosphorSaver.saver
rm -rf "$OUT"; mkdir -p "$OUT/Contents/MacOS"
cp macos/Info.plist "$OUT/Contents/Info.plist"
clang -bundle -fobjc-arc -O2 -Wall -Wno-deprecated-declarations \
  -arch arm64 -arch x86_64 -mmacosx-version-min=10.15 \
  macos/PhosphorSaverView.m core/phosphor.c \
  -framework ScreenSaver -framework Cocoa -framework OpenGL \
  -o "$OUT/Contents/MacOS/PhosphorSaver"
codesign --force --sign - "$OUT"
echo "built $OUT"
