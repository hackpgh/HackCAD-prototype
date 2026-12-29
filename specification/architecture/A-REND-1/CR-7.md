---
id: A-REND-1.CR-7
target: A-REND-1
kind: correction
version: pending
date: 2026-12-28
issue: "#107"
summary: "as built (#107): the four displays, see-through parts and picking through"
from: 57c9e219d817
to: bc922a6b4027
---

## Clauses

@ P2 edit
~ provides: scene — bodies, each a mesh and where it stands, so that many placings share one mesh, with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; ghosts of the top's edges in the bottom view; a ghost preview as one more body drawn translucent; a colour of its own for a body, see-through when it is (a reference is neutral grey at 40 %), each pixel mixed once; [-toolpaths,-]{+four displays (shaded, shaded with edges, wireframe, x-ray); what is in front of the selection faint and with dashed edges; toolpaths and+} height fields[- and display modes-] are not built yet
@ P4 edit
~ provides: `pick(camera, size, point)` of the scene — the vertex, edge or face under the pointer by name, the point of a face, [-and -]the bodies inside a [-rectangle-]{+rectangle, all that is under a point from the front to the back, and which bodies are in front of others+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), the search for the edges that the bottom view shows as ghosts (`ghosts.*`), which reads the meshes only, and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to 24 layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. Shaded faces and edges are drawn; sections, see-through parts, materials, lighter meshes for distant parts and the other display modes wait for their stages. A body in a scene is a mesh and a placement (`placement.h`), so all placings of a part share one mesh, its lighter levels and its buffers on the graphics device; each placing is still a drawing call of its own.
+**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), the search for the edges that the bottom view shows as ghosts (`ghosts.*`), which reads the meshes only, and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to 24 layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. The view also says which of the four displays is used and which bodies are in front of the selection; these are found by `in_front.*`, which reads the meshes only and may run on any thread. Materials wait for their stage. A body in a scene is a mesh and a placement (`placement.h`), so all placings of a part share one mesh, its lighter levels and its buffers on the graphics device; each placing is still a drawing call of its own.
```
