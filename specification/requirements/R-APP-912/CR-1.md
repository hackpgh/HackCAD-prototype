---
id: R-APP-912.CR-1
target: R-APP-912
kind: correction
version: pending
date: 2026-12-22
issue: "#141"
summary: "as built (#141): lighter meshes while the camera moves, HackCAD --measure-startup and --measure-orbit, and the benchmark names of the floor run"
from: a0d299f86818
to: c92ac7311c74
---

## Clauses

@ C4 edit
~ A-REND-1 MUST use a lighter mesh only where its outline is within 1 pixel of the full mesh on [-screen-]{+screen, unless C2 cannot be held otherwise+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,4 +6,4 @@
 
-**Given** a scene of 200 instances with 10,000 triangles each, 2,000,000 in all (off-screen renderer test).
-**When** the camera orbits once in 120 frames.
-**Then** the renderer's counter never exceeds 500,000 triangles in a frame, and every instance is drawn in every frame in which it is in view.
+**Given** a scene of 200 balls with 10,000 triangles each, 2,000,000 in all, in an off-screen 3D view of 1920 × 1080 (Qt Test `viewport_detail_test`; `scene_tests` checks the same on the renderer's choice alone).
+**When** the camera orbits in 120 frames of 3°, turning up and down by a quarter of a degree.
+**Then** the renderer's counter never exceeds 500,000 triangles in a frame, and every ball is drawn in every frame in which it is in view.
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,4 +6,4 @@
 
-**Given** the same scene.
-**When** the camera stops, and a picture is taken 500 ms later; and each lighter mesh is drawn alone at the distance where it is first used.
-**Then** the still picture equals one drawn with lighter meshes turned off, and each outline differs from the full mesh by at most 1 pixel.
+**Given** the same scene, seen from 50, 120 and 400 mm; and one ball of 10,000 triangles with each of its lighter meshes (Qt Test `viewport_detail_test`).
+**When** the camera stops, and the view is drawn once it has stood still for 250 ms (`Viewport::SETTLE_MS`); and each lighter mesh is drawn alone at the distance where it is first used, and so is the full mesh.
+**Then** the still frame draws no lighter mesh and all 2,000,000 triangles, as a frame with lighter meshes turned off; and no pixel of a lighter mesh's outline is more than 1 pixel from the full mesh's outline.
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -6,4 +6,4 @@
 
-**Given** the shop PC with 8 GB of memory and integrated graphics, and the built-in 500,000-triangle test scene in a 1920 × 1080 window.
-**When** `HackCAD --measure-orbit` runs for 10 s.
-**Then** at least 95% of frames take 16.7 ms or less.
+**Given** the shop PC with 8 GB of memory and integrated graphics, and the built-in scene of 50 balls of 10,000 triangles, 500,000 in all, in a 1920 × 1080 window.
+**When** `HackCAD --measure-orbit` runs: the camera turns 0.6° each frame for 10 s, then stands still, and the app prints JSON with `frames`, `median_ms`, `p95_ms`, `within_16_7_ms`, `on_refresh` (the part of the frames that missed no refresh of the display), `full_detail_ms`, `refresh_hz` and the graphics device, and exits with 0. `HackCAD --measure-orbit 2000000` does the same with 200 balls.
+**Then** `within_16_7_ms` is at least 0.95.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Turning, moving and zooming a model of 500,000 triangles runs at 60 frames per second on the hardware floor. For larger models the renderer swaps parts that look small on screen for lighter versions, so that it never draws more than 500,000 triangles while the view is moving. When the view stops, the full detail comes back within half a second. A light version keeps the outline: no edge moves by more than one pixel on screen.
+**Requirement.** Turning, moving and zooming a model of 500,000 triangles runs at 60 frames per second on the hardware floor. For larger models the renderer swaps parts that look small on screen for lighter versions, so that it never draws more than 500,000 triangles while the view is moving. When the view stops, the full detail comes back within half a second. A light version keeps the outline: no edge moves by more than one pixel on screen. Only when the lightest such versions still come to more than 500,000 triangles do the parts smallest on screen get lighter versions than that, so that the limit holds.
 
```
