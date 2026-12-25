---
title: Speed on the hardware floor
---

# Speed on the hardware floor

How HackCAD keeps a large model turning smoothly, how it measures its own start and its frames, and what has been measured so far.
It realizes part of A-REND-1 (K2) and A-UI-1, and implements R-APP-911, R-APP-912 and part of R-APP-024 (since #141). The benchmarks
that CI compares are on [Automatic builds](ci.md#the-comparison-of-times); the 3D view itself is on [3D view](viewport.md).

**Nothing on this page has been measured on the hardware floor** (a PC with 8 GB of memory and integrated graphics). The numbers
come from a much faster Mac; see [What needs the floor machine](#what-needs-the-floor-machine).

## Lighter meshes while the camera moves

```mermaid
flowchart TD
  move["The camera moves<br/><small>Viewport::cameraMoved()</small>"] --> settle["m_settle starts again<br/><small>250 ms, Viewport::SETTLE_MS</small>"]
  settle -->|"while it runs: View::moving"| draw["Renderer draws"]
  draw --> lighten["render::lighten()<br/><small>scene, camera, size</small>"]
  lighten --> levels["Body::levels()<br/><small>made once, the first time it moves</small>"]
  lighten --> frame["at most 500,000 triangles<br/><small>Renderer::last_frame()</small>"]
  settle -->|"runs out: update()"| full["The full meshes again"]
```

- **Levels.** `Body::levels()` makes up to 13 lighter versions of a body's mesh by vertex clustering: the corners in one cell of a
  grid become one, from 256 cells across the body's largest side down to 4. A level is kept only when it has at most 80 % of the
  triangles of the one before. Each level knows its error in millimetres: how far its points are at most from the full mesh, and
  those of the full mesh from it. The faces, edges and corners keep their numbers, so selection and colours do not change.
  The levels are made the first time a body is drawn while the camera moves, all bodies of that frame in parallel; for 2 million
  triangles that frame takes about 0.1 s here.
- **The choice** (`render::lighten()`, `src/render/detail.cpp`). While the bodies in view have no more than 500,000 triangles
  (`MOVING_LIMIT`), they are drawn in full. Otherwise each body in view gets the lightest level whose error, in pixels where the body
  is nearest to the eye, is at most half a pixel (`OUTLINE_PIXELS`): half of R-APP-912 C4's one pixel, so that where a pixel's edge
  falls cannot take it over. Bodies out of view are left out.
- **When the limit wins.** If the bodies still have more than 500,000 triangles at those levels, the bodies smallest on the screen get
  coarser levels in turn until the frame fits. Then an outline can be off by more than a pixel while the camera moves: R-APP-912 C2
  is held before C4, as the corrected C4 says.
- **Back to full detail.** The view counts as moving until it has stood still for 250 ms (`Viewport::SETTLE_MS`, half of the
  500 ms of R-APP-912 C3 and R-APP-024 C4); the timer then draws the full meshes. A still view never draws a lighter mesh.

## The app measuring itself

`src/shell/self_measure.cpp` runs before anything else of the app when the first argument asks for it. Each measurement opens an
empty document of the first type on the start screen (woodworking) in a window of its own, with its settings and recovery data in a
temporary folder, prints one line of JSON and quits with 0, or with 1 when no frame comes within a minute.

| Command | What it prints |
|---|---|
| `HackCAD --measure-startup` | `process_start` (0), `window_shown`, `core_ready`, `first_frame`: milliseconds since the system started the process, as the system recorded it (`GetProcessTimes`, `sysctl` `KERN_PROC_PID`, `/proc/self/stat`) |
| `HackCAD --measure-orbit [triangles]` | A grid of balls of 10,000 triangles (500,000 when no number is given; `src/render/ball_mesh.h`) in a 1920 × 1080 window, turned 0.6° a frame for 10 s: `frames`, `median_ms`, `p95_ms`, `within_16_7_ms` and `on_refresh` (parts of the frames), `first_moving_frame_ms` (the frame that makes the levels, not counted in the others), `full_detail_ms` (from the last move to the first full frame), `most_drawn`, `most_lighter`, `triangles`, `refresh_hz`, `graphics`, `software` |

A frame time is the time between two frames drawn, so it follows the display: on a display of 120 Hz a frame on time takes 8.3 ms,
on one of 60 Hz 16.7 ms give or take the clock's jitter. On a 60 Hz display `within_16_7_ms` therefore says little; `on_refresh`,
the part of the frames shorter than one and a half refreshes, says whether frames were late.

## Measured

On an Apple M5 Pro (18 cores, macOS 27.2, built-in display of 120 Hz), an optimised build with debug information, 22 December 2026:

| What | Budget on the floor | Here |
|---|---|---|
| `--measure-startup`, median `first_frame` of five starts (R-APP-911 C1) | 3000 ms | 475 ms (399 to 559) |
| `--measure-orbit` 500,000 triangles: frames within 16.7 ms (R-APP-912 C1) | 95 % | 98.9 %, median 8.3 ms, 95th 8.7 ms, 97.3 % on a refresh |
| `--measure-orbit` 2,000,000 triangles: frame rate (R-APP-024 C3) | 30 a second | 120 a second (median 8.3 ms), at most 441,402 triangles in a frame |
| Full detail after the camera stops (R-APP-912 C3) | 500 ms | 231 to 261 ms |
| First moving frame, which makes the levels, 2,000,000 triangles | - | 24 to 149 ms |
| `orbit_levels_2m`, the levels alone | - | 107 ms |
| `orbit_choices_2m`, the choice for 120 frames | - | 16 ms, 0.14 ms a frame |

All of these are within the budgets here, but this Mac is several times faster than the floor in both processor and graphics, and
the numbers are not scaled to it: a frame's time on the graphics card cannot be scaled by `timing::slower()`, which times the processor.

## What needs the floor machine

The manual test cases R-APP-911 TC-M1, R-APP-912 TC-M1 and R-APP-024 TC-M1 are the developer's, on the shop's reference PC:

1. Restart, leave it idle for two minutes, then run `HackCAD --measure-startup` five times: the median `first_frame` under 3000 ms.
2. `HackCAD --measure-orbit` and `HackCAD --measure-orbit 2000000` on a 1920 × 1080 display: at 500,000, `within_16_7_ms` at least
   0.95 (on a 60 Hz display read `on_refresh` beside it); at 2,000,000, `median_ms` at most 33.3; `full_detail_ms` at most 500.
3. An optimised build of the tests: `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark` once each; the medians of
   `sketch_drag_200`, `preview_extrude_200` and `rebuild_50` within 16, 100 and 1000 ms.
4. Keep the output with the release (R-APP-911 V1).

## Not built yet

- R-APP-024 C5 and TC-1, TC-M1: there is no flying toaster project (S8), so its memory is neither measured nor compared.
- R-APP-024 TC-1: CI compares only what needs no graphics device, `orbit_choices_2m` and `orbit_levels_2m`. The start and the frames
  on a graphics card are not compared from one version to the next: the `benchmarks` job builds without the window.
- The levels of a body are made on the thread of the window, the first time it moves; a model of many millions of triangles holds the
  first frame up for that long.
- A lighter level's error is estimated from above, so levels are used later than they could be: safe for C4, but it saves fewer triangles.

## Tests

| Test | What it checks |
|---|---|
| `scene_tests` (`tests/render/detail_test.cpp`) | The choice on its own: numbers of faces and edges kept, each level as far from the full mesh as it says, scenes within the limit unchanged, lighter meshes only within half a pixel, the limit in an orbit of 2 million triangles, bodies out of view left out |
| `viewport_detail_test` | R-APP-912 TC-1 (an orbit of 120 frames of 2 million triangles in an off-screen view: at most 500,000 drawn, every ball in view drawn) and TC-2 (the full meshes once the view stands still, from three distances; each level alone at the distance where it is first used is within a pixel of the full mesh) |
| `self_measure_test` | R-APP-911 TC-1, `--measure-startup` in a process of its own, and `--measure-orbit 10000` printing every number TC-M1 reads |
| `orbit_benchmark` | The two cases above and the steps of a dragged [section view](section-view.md#measured), for the [comparison of times](ci.md#the-comparison-of-times) |
