---
id: R-XCH-008.CR-1
target: R-XCH-008
kind: correction
version: 0.20.7
date: 2026-12-21
issue: "#53"
summary: "as built (#53): the progress bar stands beside its words; what snaps to a mesh is a sketch's point or line, on the sketch's plane"
from: 36a8f14431de
to: e409b153e467
---

## Clauses

@ meta.design
- [DLG-EXPORT-04.E2, DLG-EXPORT-04.E3, DLG-EXPORT-04.S4, DLG-EXPORT-04.S5]
+ [DLG-EXPORT-05, DLG-EXPORT-04.E2, DLG-EXPORT-04.E3, DLG-EXPORT-04.S4, DLG-EXPORT-04.S5]
@ C6 replace
- A-UI-1 MUST let new sketches and features snap to the mesh's vertices.
+ A-UI-1 MUST let the lines and points of a sketch snap to the vertices of a mesh within 6 px, seen on the sketch's plane; features take them through their sketch.

## Files

(none)
