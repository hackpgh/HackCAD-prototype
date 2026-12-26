---
id: R-XCH-008
title: Meshes as references
status: active
version: pending
rev: 2
page: REQ.XCH
slot: reqs
order: 8
source: [F-XCH-3.AC4, F-XCH-3.AC5, F-XCH-3.C2, SRC-15#p18, SRC-16#p9, SRC-15#p51]
constrained_by: [A-XCH-1, A-DOC-1, A-REND-1]
design: [DLG-EXPORT-05, DLG-EXPORT-04.E2, DLG-EXPORT-04.E3, DLG-EXPORT-04.S4, DLG-EXPORT-04.S5]
requires: [R-XCH-006]
hash: cfcbf4220c20
pins: [specification@0.21.1]
refs: [A-DOC-1, A-REND-1, A-UI-1, A-XCH-1, R-FAB-002]
---

C1: A-XCH-1 MUST read binary and ASCII STL, OBJ and 3MF meshes of up to 2 million triangles.
C2: A-DOC-1 MUST add a mesh only as a reference body, stored in the project.
C3: A-UI-1 MUST ask for the units of an STL or OBJ file, suggest millimetres and show the resulting size before import; 3MF units are read from the file.
C4: A-REND-1 MUST draw a reference in neutral grey at 40 % opacity with a lock icon in the tree.
C5: A-DOC-1 MUST allow a reference mesh to be moved, hidden and removed, and refuse to cut, join or fillet it, with a reason.
C6: A-UI-1 MUST let the lines and points of a sketch snap to the vertices of a mesh within 6 px, seen on the sketch's plane; features take them through their sketch.
C7: A-XCH-1 MUST leave reference meshes out of every export and parts list, but for the export of that one body alone when the member picked it (R-FAB-002.C1).
V1: A part built around a Blender mesh exports without the mesh.
