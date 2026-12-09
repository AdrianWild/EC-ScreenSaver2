# Phosphor Saver

A generative screen saver for macOS, Windows and Linux. It plays an endless, never-repeating
title sequence of abstract macro views of glowing screens — scan lines, dot matrices, colour
bars, drifting orbs — cut together with hard cuts, flash frames and focus pulls, and finished
with film grain, halation and gate weave. Everything is drawn by fragment shaders; there are
no video or image assets.

![Phosphor Saver running](docs/images/demo.gif)

## Screens

| | |
|---|---|
| ![Scan columns](docs/images/scan-columns.jpg) | ![Colour noise](docs/images/colour-noise.jpg) |
| ![Rainbow bars](docs/images/rainbow-bars.jpg) | ![Dot field](docs/images/dot-field.jpg) |
| ![Grid bands](docs/images/grid-bands.jpg) | ![Barcode](docs/images/barcode.jpg) |
| ![Mirror](docs/images/mirror.jpg) | ![Title](docs/images/title.jpg) |

All 23 screen types, one frame from each shot:

![Every shot](docs/images/all-shots.jpg)

## Try it in a browser

Open [`phosphor-saver.html`](phosphor-saver.html) in any browser with WebGL. Click or press
`F` for full screen.

| URL switch | Effect |
|---|---|
| `?order=1` | Play the shots in their authored order with no randomness |
| `?seed=123` | Make a random run repeatable |
| `?fill=1` | Crop to fill the screen instead of letterboxing the 2.40:1 picture |
| `?t=12.5` | Freeze at a given second |

## Install

Ready-made builds are in [`desktop/dist`](desktop/dist).

| Platform | File | Install |
|---|---|---|
| macOS 10.15+ (Intel and Apple silicon) | `PhosphorSaver.saver` / `PhosphorSaver-macOS.zip` | Double-click and choose Install, then select it in the Screen Saver settings |
| Windows 10/11, 64-bit | `PhosphorSaver.scr` | Right-click and choose Install |
| Linux, X11 | `phosphor-saver-linux-src.tar.gz` | `make && sudo make install` in `linux/` (XScreenSaver module) |

The macOS bundle is ad-hoc signed and the Windows file is unsigned, so each system may ask
you to confirm before running it. See [`desktop/BUILDING.md`](desktop/BUILDING.md) for
details, options and troubleshooting.

## How it works

```
scene shader (one per shot)  ->  4-level blur pyramid  ->  film composite
```

- **Scenes** — 23 fragment shaders, each drawing one kind of screen in a 1920 x 800 space,
  stepped at 24 fps.
- **Blur pyramid** — supplies per-shot defocus (focus pulls) and the glow around highlights.
- **Film composite** — chromatic aberration, gate weave, line texture, grain, dust,
  vignette and highlight roll-off.
- **Playlist** — every cycle reshuffles the shots, leaves a few out, and gives each one a
  new seed, pan, zoom, mirror, hue shift and length, so no two cycles are the same.

The HTML page is the single source of truth. `desktop/tools/export.js` turns its shaders and
shot list into `desktop/core/shaders.h`, and one C renderer (`desktop/core/phosphor.c`,
OpenGL 2.1) is shared by the three platform front ends.

## Build from source

```sh
./desktop/macos/build.sh      # needs the Xcode command line tools
./desktop/windows/build.sh    # needs mingw-w64 (cross-compiles from macOS or Linux)
make -C desktop/linux         # needs libx11-dev and libgl1-mesa-dev
```

Each script re-runs the exporter first when Node.js is available.

## Repository layout

```
phosphor-saver.html     browser version and source of all shaders
desktop/core/           shared C renderer and generated shaders.h
desktop/macos/          ScreenSaverView module
desktop/windows/        Win32 .scr
desktop/linux/          X11 / XScreenSaver module
desktop/tools/          exporter and macOS test tools
desktop/dist/           ready-made builds
docs/images/            README pictures
```

## Changing the title

The last shot shows a title. Set `LOGO_TEXT` near the top of the `SCENES` block in
`phosphor-saver.html` and rebuild. Letters currently drawn: C D E G I L N S T.

## Status

The macOS build has been run on Apple silicon; the Windows build has been run under Wine
only; the Linux source has not been compiled yet. No license has been chosen yet.
