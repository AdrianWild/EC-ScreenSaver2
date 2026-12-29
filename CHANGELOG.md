# Changelog

## v1.1.0 - 2026-12-28

- Each hold now stays up for 6 to 30 seconds, picked afresh every time: three to fifteen times its
  listed length (`HOLD_MIN` and `HOLD_MAX` in `web/index.html`), and never more than `MAX_SECONDS` (30).
  Before, holds lasted about 1.5 to 2.5 seconds. The short flash inserts keep their length.
- A held scene keeps moving at its own speed instead of being slowed down to fit the longer hold.
  Three scenes whose shapes would leave, thin out or fill the picture (`SPAN_CAP`) slow down instead.
- The push in and the drift now cover a set distance over the whole shot, however long it is held.
- More variation in every shot (`VARIATION` in `web/index.html`): the slow push in is sometimes a
  pull back, the picture drifts in its own direction, and pace, exposure, focus, glow and dust
  all differ a little each time. The title shot keeps its timing and focus.
- The scene with three yellow bars, the scene with the glitching scan block and the three slit
  columns each have a star
  field behind them that drifts in ten depths, the nearer stars larger, brighter and faster, in
  place of their still specks. Stars at the same depth move at slightly different speeds, the
  nearest ones most of all.
- The yellow blobs breathe: each swells and shrinks, bobs and pulses at its own rate, and their
  outlines waver.
- The green and blue orbs each wander on their own path and breathe gently, instead of sliding
  straight up the picture.
- The three slit columns (violet-red, yellow, blue-green) slowly spread sideways, every row at
  its own rate and to its own distance, so their edges turn ragged as the shot goes on.
- Every number readout now counts: its right-hand digits flick over several times a second and
  each digit to the left changes more slowly.
- On the title, a soft shadow travels along the lettering from one end to the other and back,
  dimming each letter as it passes. The line through the title and the glow stay bright.
- The dot mesh under the scan-line blocks has a slow blue plasma running through it.
- The amber barcode strip is no longer flat: every bar carries a brown-to-cream gradient that
  slides slowly along it, and the rows of dashes below have gradients running along them.
- The gold columns crossing the flickering blue bars each travel at their own speed, some against
  the flow, easing faster and slower as they go.
- The red patch at the bottom left of the scan-line blocks is boiling lava: a dark crust churning
  over glowing seams, with bubbles that swell, burst in a flash and leave a fading ring.
- The brown fog beside the dim stack of yellow bars billows and folds as it rolls in toward the
  bars, its front creeping up to them and falling back, and it catches their yellow where it gets near.
- The blue scan-line columns that break into droplets have a star field drifting slowly down
  the picture behind them, in place of their still specks.
- In the comb scene, the orange, brown and cream lines are beams of light thrown up from the
  ground: pulses climb each one at its own speed, the beams sway and breathe, and the glow off
  their tips flickers upward. Their height is unchanged.
- The two rows of blue cells turn like the rims of meshed gears seen edge-on: the cells travel
  sideways, crowding together and darkening toward the sides, the two rows in opposite directions.
- The largest of the three comets carries an oil film: marbled pools that fold into each other,
  with a faint rainbow sheen, in place of its blocky speckle.
- `?hold=2` on the browser page fixes the stretch, for testing.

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
