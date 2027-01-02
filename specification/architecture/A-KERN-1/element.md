---
id: A-KERN-1
title: Kernel adapter
status: active
version: pending
rev: 5
page: ARCH.1
slot: elements
order: 4
level: component
realizes: [F-FEAT-1, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-7, F-FEAT-9, F-XCH-3, F-DRW-1]
hash: a809ee40941c
---

P1: provides: solids — make, extrude, revolve, sweep, loft, boolean, fillet, chamfer, shell, draft, split, thread, and a carving: a smooth surface over a grid of at most 400 × 400 heights, closed to a body, flat or round a cylinder or a cone
P2: provides: measure — volume and area (of a body with a surface of more than 100 spans by the kernel's plain method, as its adaptive one takes most of a minute), bounding box, centre of mass, distance, interference volume, face and edge counts
P3: provides: `tessellate(shape, chord, angle)` — triangles per face and polylines per edge
P4: provides: hidden-line projection of a shape on a plane, as visible and hidden 2D curves
P5: provides: STEP read (AP203, AP214 and AP242) and write (AP242 and AP214), and binary shape storage for the cache
P6: provides: operation history — for every operation, which input faces and edges were modified, generated or deleted
K1: OCCT headers and types MUST NOT appear outside this element
K2: Every operation MUST return a result or an error value; no kernel exception leaves the adapter
K3: A result that fails the kernel's validity check MUST be returned as an error, not as a shape
K4: OCCT MUST be linked dynamically on the desktop, and HackCAD MUST NOT use its viewer: it includes and links no viewer module itself, and loads no drawing backend; `TKService`, `TKV3d` and `TKVCAF` are loaded only because the kernel's STEP module links them
K5: Operations MUST be safe to call from several worker threads on separate shapes, also as the first use of the kernel in the process, and MUST give each thread the result it would get alone
K6: A shape kept as text MUST be read by HackCAD's own checked reader, never by the kernel's, and a text that is not a consistent shape MUST be returned as an error, whatever it holds
