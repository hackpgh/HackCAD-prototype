---
id: R-SKT-041
title: Reference overlays line up but never join in
status: active
version: pending
rev: 3
page: REQ.SKT
slot: reqs
order: 41
source: [F-SKT-10.C4, F-SKT-10.C5, F-SKT-10.AC4, F-SKT-10.AC5, F-SKT-10.AC6]
constrained_by: [A-DOC-1, A-EVAL-1, A-KERN-1, A-REND-1, A-SOLV-1, A-UI-1, A-XCH-1]
requires: [R-SKT-040, R-SKT-026]
design: [SCR-SKETCH-01, SCR-SKETCH-02.E9, SCR-SKETCH-02.S7, SCR-SKETCH-02.I5, SCR-SKETCH-02.I6, UXR-SKETCH-001.C1, UXR-SKETCH-001.C2]
hash: 49968c0640e8
pins: [specification@0.21.4]
refs: [A-DOC-1, A-EVAL-1, A-KERN-1, A-REND-1, A-SOLV-1, A-UI-1, A-XCH-1, R-LIB-019]
---

C1: A-REND-1 MUST draw a reference overlay in violet dashes with a REF label, and use that violet for no other line.
C2: A-UI-1 MUST snap to the points, centres, edges and midpoints of a reference, and let constraints and dimensions use them.
C3: A-SOLV-1 MUST treat a reference as fixed in the sketch that shows it, and never count it as free.
C4: A-EVAL-1 MUST update the reference when its source changes, before the sketch is solved.
C5: A-KERN-1 MUST leave references out of regions.
C6: A-DOC-1 MUST place a reference where its source lies in the project, seen square to the open sketch, and let it be moved, turned in 90° steps or mirrored.
C7: A-DOC-1 MUST on Copy into sketch turn a reference, or its selected lines, into ordinary geometry and keep the constraints made to them.
C8: A-DOC-1 MUST hide, show or remove a reference on request; constraints to a hidden reference stay in force, and on removal the geometry stays where it is and becomes free.
C9: A-EVAL-1 MUST refuse a reference that would make a loop, with the reason.
C10: A-XCH-1 MUST leave references out of every export.
C11: A-EVAL-1 MUST keep the geometry of a reference where it last was when its source sketch is gone, and mark the reference as lost.
C12: A-UI-1 MUST list the references of the open sketch by name, hidden ones too, each with what C6, C7 and C8 offer and with its source: the other sketch's name and "linked", "Library part" for the shape of a library part (R-LIB-019), or "Source lost".
V1: A board sketch is lined up with a case's opening; the case is changed, and the regions and the export are checked.
