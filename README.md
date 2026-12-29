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

Open [`web/index.html`](web/index.html) in any browser with WebGL. Click or press
`F` for full screen.

| URL switch | Effect |
|---|---|
| `?order=1` | Play the shots in their authored order with no randomness |
| `?seed=123` | Make a random run repeatable |
| `?fill=1` | Crop to fill the screen instead of letterboxing the 2.40:1 picture |
| `?t=12.5` | Freeze at a given second |
| `?hold=2` | Hold every shot for a fixed multiple of its listed length |

## Download and install

Get the latest builds from the [Releases page](https://github.com/adrianwild/EC-ScreenSaver2/releases/latest).

| Platform | Download | Install |
|---|---|---|
| macOS 10.15 or later (Intel and Apple silicon) | [PhosphorSaver-macOS.zip](https://github.com/adrianwild/EC-ScreenSaver2/releases/latest/download/PhosphorSaver-macOS.zip) | Unzip, double-click `PhosphorSaver.saver`, choose Install, then select it in the Screen Saver settings |
| Windows 10/11, 64-bit | [PhosphorSaver.scr](https://github.com/adrianwild/EC-ScreenSaver2/releases/latest/download/PhosphorSaver.scr) | Right-click `PhosphorSaver.scr`, choose **Install** |
| Linux, X11 (source) | [phosphor-saver-linux-src.tar.gz](https://github.com/adrianwild/EC-ScreenSaver2/releases/latest/download/phosphor-saver-linux-src.tar.gz) | Unpack, then `make && sudo make install` in `linux/` (XScreenSaver module) |

Releases published by the build workflow also carry `phosphor-saver-linux-x86_64.tar.gz`, a
ready-built Linux program.

The macOS bundle is ad-hoc signed and the Windows file is unsigned, so each system asks you
to confirm before running it:

- **macOS** - if it refuses to open, right-click the `.saver` and choose Open, or run
  `xattr -dr com.apple.quarantine PhosphorSaver.saver`.
- **Windows** - on the SmartScreen prompt choose More info, then Run anyway.

See [`docs/BUILDING.md`](docs/BUILDING.md) for options and troubleshooting, and
[`CHANGELOG.md`](CHANGELOG.md) for what each release contains.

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
  new seed, pan, zoom direction, drift, pace, exposure, focus, glow, mirror and hue shift, so no
  two cycles are the same. Each hold lasts 6 to 30 seconds.

Settings near the shot list in `web/index.html` control this: `VARIATION` (how much each
shot differs from one showing to the next; 0 turns the per-shot differences off), `HOLD_MIN` /
`HOLD_MAX` (the range each hold's listed length is multiplied by; 3.0 and 15.0, so a 2-second
hold lasts 6 to 30 seconds) and `MAX_SECONDS` (the longest any hold may run; 30).

The HTML page is the single source of truth. `shaders/gen.js` turns its shaders and
shot list into `shaders/shaders.h`, and one C renderer (`core/phosphor.c`,
OpenGL 2.1) is shared by the three platform front ends.

## Build from source

```sh
sh mac/build.sh      # needs the Xcode command line tools
sh windows/build.sh    # needs mingw-w64 (cross-compiles from macOS or Linux)
make -C linux          # needs libx11-dev and libgl1-mesa-dev
```

Each script re-runs the exporter first when Node.js is available. Results land in
`mac/build/`, `windows/build/` and `linux/phosphor-saver`, which are not committed.

## Releases

Binaries are published as GitHub Releases, not stored in the repository.
[`.github/workflows/build.yml`](.github/workflows/build.yml) builds all three platforms
on GitHub's runners. Pushing a tag publishes a release with the files attached:

```sh
git tag v1.0.1
git push origin v1.0.1
```

"Run workflow" on the Actions tab builds without publishing.

## Repository layout

```
web/index.html      browser version and source of all shaders
shaders/            gen.js and the shaders.h it generates from the web page
core/               C renderer shared by all three desktop builds
mac/                ScreenSaverView module
windows/            Win32 .scr, built with mingw-w64
linux/              X11 / XScreenSaver module
tools/              macOS test tools
.github/workflows/  builds all three platforms and publishes releases
CHANGELOG.md        release history
docs/BUILDING.md    build options and troubleshooting
docs/images/        README pictures
```

## Changing the title

The last shot shows a title. Set `LOGO_TEXT` near the top of the `SCENES` block in
`web/index.html` and rebuild. Letters currently drawn: C D E G I L N S T.

## Status

| Build | State |
|---|---|
| macOS | Built as a universal bundle and run on Apple silicon (macOS 26). Not yet tried on macOS 12 Monterey itself. |
| Windows | Cross-compiled with mingw-w64 and run in a window under Wine. Not yet tried on a Windows PC. |
| Linux | Source only so far; not yet compiled on Linux. The build workflow is the first place it gets compiled. |

No license has been chosen yet.
