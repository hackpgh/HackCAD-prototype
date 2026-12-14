---
id: A-KERN-1
title: Kernel adapter
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 4
level: component
realizes: [F-FEAT-1, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-7, F-FEAT-9, F-XCH-3, F-DRW-1]
hash: c62524c4d15a
---

P1: provides: solids — make, extrude, revolve, sweep, loft, boolean, fillet, chamfer, shell, draft, split, thread
P2: provides: measure — volume, area, bounding box, centre of mass, distance, interference volume, face and edge counts
P3: provides: `tessellate(shape, chord, angle)` — triangles per face and polylines per edge
P4: provides: hidden-line projection of a shape on a plane, as visible and hidden 2D curves
P5: provides: STEP read and write (AP214 and AP242), and binary shape storage for the cache
P6: provides: operation history — for every operation, which input faces and edges were modified, generated or deleted
K1: OCCT headers and types MUST NOT appear outside this element
K2: Every operation MUST return a result or an error value; no kernel exception leaves the adapter
K3: A result that fails the kernel's validity check MUST be returned as an error, not as a shape
K4: OCCT MUST be linked dynamically on the desktop and built without its viewer modules
K5: Operations MUST be safe to call from several worker threads on separate shapes
<!-- file: prose.md -->
A thin layer around Open CASCADE (OCCT) 8, the only place in HackCAD that includes its headers. It offers the operations HackCAD needs in HackCAD's own terms: create, extrude, boolean, fillet, shell, draft, tessellate, hide lines, read and write STEP (SRC-17#p3).

The layer exists for two reasons. If a better kernel matures, it can replace OCCT here without changing features or shells. And every operation returns, with its result, the history of which input faces and edges became which output faces and edges, which persistent naming needs.

Kernel failures on fillets and booleans are a known high risk (SRC-15#p61), so each operation catches OCCT exceptions, checks that the result is valid, retries with a wider tolerance where that is safe, and otherwise returns a reason the user can act on, such as the largest fillet radius that still works.
