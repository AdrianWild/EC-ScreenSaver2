# Building Phosphor Saver

All three builds share one renderer (`core/phosphor.c`) and use the shaders and shot
list exported from `phosphor-saver.html` (repository root) by `tools/export.js`. Edit the HTML, run a
build script, and every platform picks up the change.

| Platform | Ready-made file | Rebuild |
|---|---|---|
| macOS 10.15+ (Intel and Apple silicon) | `dist/PhosphorSaver.saver` (also zipped) | `./macos/build.sh` |
| Windows 10/11, 64-bit | `dist/PhosphorSaver.scr` | `./windows/build.sh` (needs mingw-w64) |
| Linux, X11 | `dist/phosphor-saver-linux-src.tar.gz` (source) | `make` in `linux/` |

## macOS
Double-click `PhosphorSaver.saver` and choose Install, then pick "Phosphor Saver" in
System Preferences > Desktop & Screen Saver. The bundle is ad-hoc signed, not notarized:
if you copy it to another Mac and macOS refuses to open it, right-click it and choose
Open, or run `xattr -dr com.apple.quarantine PhosphorSaver.saver`.

## Windows
Right-click `PhosphorSaver.scr` and choose Install (or copy it to `C:\Windows\System32`).
It is unsigned, so SmartScreen may ask for confirmation. `PhosphorSaver.scr /w` runs it
in a window; `/s` runs it full screen.

## Linux
    tar xzf phosphor-saver-linux-src.tar.gz && cd phosphor-saver-linux/linux
    sudo apt install build-essential libx11-dev libgl1-mesa-dev     # or your distro's equivalent
    make
    ./phosphor-saver -fullscreen          # try it; any key quits
    sudo make install                     # installs as an XScreenSaver module
Then add `GL: phosphor-saver -root \n\` to the `programs:` list in `~/.xscreensaver`.
XScreenSaver needs an X11 session; GNOME and KDE on Wayland do not run screen savers.

## Options
The Linux program takes `-ordered` (fixed shot order), `-fill` (crop instead of
letterbox) and `-seed N`. The macOS and Windows builds always play a fresh random run.
