---
id: A-REND-1.CR-2
target: A-REND-1
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: 4b26da7ba9eb
to: d5762e1887b1
---

## Clauses

@ P2 replace
- provides: scene — bodies, ghosts, sketches, dimensions, toolpaths and height fields, each with its display mode
+ provides: scene — bodies with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; ghosts, toolpaths, height fields and display modes are not built yet
@ P3 edit
~ provides: camera — orbit, pan, zoom, {+trackball turning and tilt, +}standard views, perspective and [-orthographic,-]{+orthographic;+} linked cameras{+ are not built yet+}
@ P4 edit
~ provides: `pick(camera, size, point)` of the scene — the [-face,-]{+vertex,+} [-edge, sketch item-]{+edge+} or [-part-]{+face+} under the [-pointer,-]{+pointer+} by [-name-]{+name, the point of a face, and the bodies inside a rectangle+}
@ P5 edit
~ provides: `picture(scene, view)` — off-screen [-pictures-]{+pictures,+} [-for-]{+used by tests and where there is no display window;+} history [-steps,-]{+step pictures and+} thumbnails [-and-]{+are+} [-tests-]{+not built yet+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Large models are kept smooth by drawing repeated parts once with many transforms and by switching distant parts to lighter meshes.
+
+**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to eight layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. Shaded faces and edges are drawn; sections, see-through parts, materials, instancing, lighter meshes for distant parts and the other display modes wait for their stages.
```
