---
id: A-REND-1
title: Viewport renderer
status: active
version: pending
rev: 7
page: ARCH.1
slot: elements
order: 22
level: container
realizes: [F-VIEW-1, F-VIEW-2, F-VIEW-3, F-VIEW-4, F-VIEW-6, F-HIST-3, F-HIST-5, F-FEAT-2, F-CAM-4]
hash: bc922a6b4027
refs: [A-API-1, R-HIST-011]
---

P1: provides: `start(window)` and `draw(scene, view)` — draw into a window the shell owns, at the size and scale given with each view
P2: provides: scene — bodies, each a mesh and where it stands, so that many placings share one mesh, with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; ghosts of the top's edges in the bottom view; a ghost preview as one more body drawn translucent; a colour of its own for a body, see-through when it is (a reference is neutral grey at 40 %), each pixel mixed once; four displays (shaded, shaded with edges, wireframe, x-ray); what is in front of the selection faint and with dashed edges; toolpaths and height fields are not built yet
P3: provides: camera — orbit, pan, zoom, trackball turning and tilt, standard views, perspective and orthographic; linked cameras are not built yet
P4: provides: `pick(camera, size, point)` of the scene — the vertex, edge or face under the pointer by name, the point of a face, the bodies inside a rectangle, all that is under a point from the front to the back, and which bodies are in front of others
P5: provides: `picture(scene, view)` — off-screen pictures, used by tests and where there is no display window; the history step pictures are drawn this way (R-HIST-011); file thumbnails are not built yet
U1: uses A-API-1 — meshes, edge polylines, overlays and simulation frames
K1: The renderer MUST only use the WebGPU interface; no direct Direct3D, Metal, Vulkan or OpenGL calls
K2: The view MUST run at 60 frames per second with 500,000 triangles on the hardware floor, using lighter meshes beyond that
K3: The renderer MUST NOT compute or change geometry
K4: If no suitable graphics device is found, the app MUST say so in plain words and keep the document safe; it MUST NOT crash
K5: A lost graphics device MUST be recreated without losing the document
