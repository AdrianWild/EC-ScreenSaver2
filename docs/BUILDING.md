# Building Phosphor Saver

All three builds share one renderer (`core/phosphor.c`) and use the shaders and shot list
exported from `web/index.html` by `shaders/gen.js`. Edit the HTML,
run a build script, and every platform picks up the change.

Run the commands below from the repository root. The scripts are called with `sh` so they
work even when the files have lost their executable flag (as happens with web uploads).

| Platform | Command | Result | Needs |
|---|---|---|---|
| macOS 10.15+ (Intel and Apple silicon) | `sh mac/build.sh` | `mac/build/PhosphorSaver.saver` | Xcode command line tools |
| Windows 10/11, 64-bit | `sh windows/build.sh` | `windows/build/PhosphorSaver.scr` | mingw-w64 (`brew install mingw-w64` or `sudo apt install mingw-w64`) |
| Linux, X11 | `make -C linux` | `linux/phosphor-saver` | `build-essential libx11-dev libgl1-mesa-dev` |

Node.js is optional: when present, the scripts regenerate `shaders/shaders.h` from the HTML
first. Without it they use the committed `shaders.h`.

## macOS
Double-click `PhosphorSaver.saver` and choose Install, then pick "Phosphor Saver" in
System Preferences > Desktop & Screen Saver (System Settings > Screen Saver on newer
versions). The bundle is ad-hoc signed, not notarized: if macOS refuses to open it,
right-click it and choose Open, or run `xattr -dr com.apple.quarantine PhosphorSaver.saver`.

To remove it, delete `~/Library/Screen Savers/PhosphorSaver.saver`.

## Windows
Right-click `PhosphorSaver.scr` and choose Install (or copy it to `C:\Windows\System32`).
It is unsigned, so SmartScreen may ask for confirmation.

| Switch | Effect |
|---|---|
| `/s` | Run full screen on every monitor |
| `/w` | Run in a window (Esc closes it) |
| `/p <hwnd>` | Preview inside the Screen Saver Settings dialog |
| `/c` | Settings (there are none) |

## Linux
    make -C linux
    ./linux/phosphor-saver -fullscreen     # try it; any key quits
    sudo make -C linux install             # installs as an XScreenSaver module

Then add `GL: phosphor-saver -root \n\` to the `programs:` list in `~/.xscreensaver` and
choose it in `xscreensaver-settings`. XScreenSaver needs an X11 session; GNOME and KDE on
Wayland do not run screen savers, so use `-fullscreen` there.

| Switch | Effect |
|---|---|
| `-root` / `-window-id ID` | Draw into XScreenSaver's window |
| `-fullscreen` | Own full-screen window |
| `-ordered` | Fixed shot order |
| `-fill` | Crop to fill instead of letterboxing |
| `-seed N` | Repeatable run |

The macOS and Windows builds always play a fresh random run and have no options.

## Making a release

1. Update `CHANGELOG.md`, and the version in `mac/Info.plist` and
   `windows/phosphor.rc`.
2. Commit, then tag and push: `git tag v1.0.1 && git push origin main v1.0.1`.
3. The "Build and release" workflow builds macOS, Windows and Linux and publishes a
   Release with these files:

| File | Contents |
|---|---|
| `PhosphorSaver-macOS.zip` | Universal `.saver` bundle |
| `PhosphorSaver.scr` | Windows screen saver |
| `phosphor-saver-linux-x86_64.tar.gz` | Linux program, XScreenSaver config and install notes |
| `phosphor-saver-linux-src.tar.gz` | Linux source (`core/`, `linux/` and `shaders/shaders.h`) |
| `SHA256SUMS.txt` | Checksums |

To publish by hand instead, build locally, then on GitHub choose Releases > Draft a new
release and attach the files.

## Checking a build (macOS)

`tools/phtest_mac.c` renders chosen moments offscreen with the shared renderer and writes
BMP files; `tools/savertest_mac.m` loads a built `.saver` the way the system does and saves
a frame.

    clang -std=c99 -O2 -Wno-deprecated-declarations tools/phtest_mac.c core/phosphor.c \
      -framework OpenGL -o phtest
    ./phtest frame 1 1 3.0 13.0 48.5        # prefix, seed, ordered, then times in seconds

    clang -fobjc-arc -Wno-deprecated-declarations tools/savertest_mac.m \
      -framework Cocoa -framework ScreenSaver -framework OpenGL -o savertest
    ./savertest "$PWD/mac/build/PhosphorSaver.saver" frame.bmp

On Windows, setting the `PHOSPHOR_SELFTEST` environment variable to a file path and running
`PhosphorSaver.scr /w` saves one frame to that path after three seconds and quits.
