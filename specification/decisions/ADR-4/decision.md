---
id: ADR-4
title: One WebGPU renderer through Dawn
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 4
hash: 73f463aa6637
---

D1: One renderer is written against the WebGPU interface and runs through Dawn on the desktop
O1: rejected: three.js on WebGL 2 — works only inside a browser
O2: rejected: a native renderer for each OS — the same work three times
O3: rejected: Open CASCADE's own viewer — ties the view to the kernel and is not WebGPU, so it could not serve the web version
C1: The renderer takes meshes only and is shared by all shells
C2: Only the WebGPU interface is used, so Dawn can be swapped for another implementation
