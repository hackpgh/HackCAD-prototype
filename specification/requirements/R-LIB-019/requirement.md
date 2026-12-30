---
id: R-LIB-019
title: Bring a library part's shape into the open sketch
status: active
version: 0.21.1
rev: 1
page: REQ.LIB
slot: reqs
order: 19
hash: 6020d24994d5
source: [F-SKT-13.C1, F-SKT-13.C2, F-SKT-13.C3, F-SKT-13.C5, F-SKT-13.C6, F-SKT-13.C7, F-SKT-13.AC3, F-SKT-13.AC5, F-SKT-13.AC6, F-SKT-13.AC7, SRC-44, F-SKT-13.AC8]
constrained_by: [A-DOC-1, A-FILE-1, A-LIB-1, A-UI-1, M-SKT-1]
requires: [R-LIB-018, R-LIB-002, R-SKT-039, R-SKT-040, R-SKT-041]
design: [SCR-LIB-01.E9, SCR-LIB-01.S6, SCR-LIB-01.I5, DLG-SKETCH-05.E3, DLG-SKETCH-05.S3, DLG-SKETCH-05.I3, UC-SKETCH-11]
refs: [A-DOC-1, A-FILE-1, A-UI-1, R-LIB-001, R-LIB-018, R-SKT-040, R-SKT-041]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST show in the details of a library part, while a sketch is open and in place of the insert choice, the sides Top, Front and Side with a picture of the outline at the chosen size and settings, the tick "With inner edges", and the buttons "Add to this sketch" and "Show as reference".
C2: A-UI-1 MUST open the chooser of R-SKT-040.C2 when a card of the library is dropped on the canvas of an open sketch, with the sides and the tick of C1 above the two choices, and MUST NOT insert the part.
C3: A-UI-1 MUST after either choice show the shape as a ghost held at the point of R-LIB-018.C8, which follows the pointer, snaps to points of the sketch and to its origin, is turned by 90° with R and mirrored with M, is placed by a click or Enter, and is dropped with nothing changed on Esc.
C4: A-DOC-1 MUST on Add to this sketch add the shape as ordinary geometry of the open sketch with its rules and sizes, as one undo step, so that it bounds regions and can be dimensioned, turned and changed like drawn geometry.
C5: A-DOC-1 MUST on Show as reference add the shape as a reference that R-SKT-041 governs, named after the part and its size, such as "Hex nut (metric) M3, top", as one undo step.
C6: A-DOC-1 MUST keep with a reference of C5 the part, its version, its size, its settings and its side, and A-FILE-1 MUST keep the copy of the part of R-LIB-001.C6 in the project, so that the reference stays when the library is not there.
C7: A-DOC-1 MUST NOT add a part, a step or an entry in the parts list to the project by C4 or C5.
C8: A-DOC-1 MUST write the sizes of a copy as numbers in the project's units, and MUST NOT change a copy when the library part changes.
C9: A-UI-1 MUST keep the last size, side and tick for a part while the same sketch stays open.
C10: A-UI-1 MUST disable a side without a shape and give the reason of R-LIB-018.C9 as its hover text, and say it when a shape is held together as one.
C11: A-DOC-1 MUST NOT add a rule that ties a placed shape to the point or the origin it snapped to: a copy stays free to move and to turn until the member holds it.
V1: A nut and a motor are brought into a sketch by both routes, as a copy and as a reference, and the sketch, the tree, the parts list and an export are read.
