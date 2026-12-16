---
id: A-REND-1.CR-3
target: A-REND-1
kind: correction
version: 0.10.12
date: 2026-12-16
issue: "#36"
summary: "as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model"
from: d5762e1887b1
to: 9ea7fc4d8e00
---

## Clauses

@ P2 edit
~ provides: scene — bodies with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; [-ghosts,-]{+ghosts of the top's edges in the bottom view; ghost previews,+} toolpaths, height fields and display modes are not built yet

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to eight layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. Shaded faces and edges are drawn; sections, see-through parts, materials, instancing, lighter meshes for distant parts and the other display modes wait for their stages.
+**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), the search for the edges that the bottom view shows as ghosts (`ghosts.*`), which reads the meshes only, and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to 24 layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. Shaded faces and edges are drawn; sections, see-through parts, materials, instancing, lighter meshes for distant parts and the other display modes wait for their stages.
```
