---
id: A-REND-1
title: Viewport renderer
status: active
version: 0.4.3
rev: 1
page: ARCH.1
slot: elements
order: 22
level: container
realizes: [F-VIEW-1, F-VIEW-2, F-VIEW-3, F-VIEW-4, F-VIEW-6, F-HIST-3, F-HIST-5, F-FEAT-2, F-CAM-4]
hash: 4b26da7ba9eb
refs: [A-API-1]
---

P1: provides: `start(window)` and `draw(scene, view)` — draw into a window the shell owns, at the size and scale given with each view
P2: provides: scene — bodies, ghosts, sketches, dimensions, toolpaths and height fields, each with its display mode
P3: provides: camera — orbit, pan, zoom, standard views, perspective and orthographic, linked cameras
P4: provides: `pick(camera, size, point)` of the scene — the face, edge, sketch item or part under the pointer, by name
P5: provides: `picture(scene, view)` — off-screen pictures for history steps, thumbnails and tests
U1: uses A-API-1 — meshes, edge polylines, overlays and simulation frames
K1: The renderer MUST only use the WebGPU interface; no direct Direct3D, Metal, Vulkan or OpenGL calls
K2: The view MUST run at 60 frames per second with 500,000 triangles on the hardware floor, using lighter meshes beyond that
K3: The renderer MUST NOT compute or change geometry
K4: If no suitable graphics device is found, the app MUST say so in plain words and keep the document safe; it MUST NOT crash
K5: A lost graphics device MUST be recreated without losing the document
