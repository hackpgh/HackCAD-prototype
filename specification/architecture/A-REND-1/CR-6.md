---
id: A-REND-1.CR-6
target: A-REND-1
kind: correction
version: pending
date: 2026-12-28
issue: "#102"
summary: "as built (#102): a body in a scene is a mesh and a placement, so that all placings share one mesh"
from: 8a8022d0c50b
to: 57c9e219d817
---

## Clauses

@ P2 edit
~ provides: scene — [-bodies-]{+bodies, each a mesh and where it stands, so that many placings share one mesh,+} with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; ghosts of the top's edges in the bottom view; a ghost preview as one more body drawn translucent; a colour of its own for a body, see-through when it is (a reference is neutral grey at 40 %), each pixel mixed once; toolpaths, height fields and display modes are not built yet

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), the search for the edges that the bottom view shows as ghosts (`ghosts.*`), which reads the meshes only, and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to 24 layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. Shaded faces and edges are drawn; sections, see-through parts, materials, instancing, lighter meshes for distant parts and the other display modes wait for their stages.
+**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), the search for the edges that the bottom view shows as ghosts (`ghosts.*`), which reads the meshes only, and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to 24 layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. Shaded faces and edges are drawn; sections, see-through parts, materials, lighter meshes for distant parts and the other display modes wait for their stages. A body in a scene is a mesh and a placement (`placement.h`), so all placings of a part share one mesh, its lighter levels and its buffers on the graphics device; each placing is still a drawing call of its own.
```
