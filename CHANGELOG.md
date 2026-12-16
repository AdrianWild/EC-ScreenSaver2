# Changelog

## v1.0.0 - 2026-12-15

First release.

- 23 shader-drawn screen types in a shuffled, never-repeating sequence, ending on a title shot.
- Film finish: defocus and focus pulls, halation, chromatic aberration, gate weave, grain, dust.
- macOS screen saver bundle (universal, macOS 10.15 or later).
- Windows screen saver (64-bit, multi-monitor, preview support).
- Linux X11 program and XScreenSaver module (source).
- Browser version in `web/index.html`.
- Build-and-release workflow for GitHub Actions.

Repository housekeeping in this release: ready-made binaries moved out of the repository
(`desktop/build/`, `desktop/dist/`) and into GitHub Releases.

The folders now match the other Eclectic Designs screen savers: `web/index.html` (was
`phosphor-saver.html`), `shaders/`, `core/`, `mac/`, `windows/`, `linux/` and `tools/` at the top level
(were under `desktop/`), with build output in `mac/build/` and `windows/build/`. The Windows download is now the bare
`PhosphorSaver.scr` rather than a zip.
