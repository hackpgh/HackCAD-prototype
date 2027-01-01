---
id: R-SKT-044
title: Links cannot loop, and shared sketches are not deleted by accident
status: active
version: pending
rev: 2
page: REQ.SKT
slot: reqs
order: 44
source: [F-SKT-11.C3, F-SKT-11.AC3, F-SKT-11.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-043]
design: [SCR-SKETCH-06.S3, SCR-SKETCH-06.S4]
hash: cff3f1dc5eb0
pins: [specification@0.21.4]
refs: [A-DOC-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST refuse a link whose source depends, through any chain of features, on the part and step where the instance would go.
C2: A-EVAL-1 MUST return the reason as a sentence that names one chain, such as "This would make a loop: Sketch 4 is built from Extrude 1 in Plate".
C3: A-UI-1 MUST show a sketch that would loop in grey for Linked, with the reason on hover, and keep Copy available.
C4: A-EVAL-1 MUST refuse a history reorder that would make an existing link loop, with the same kind of reason.
C5: A-UI-1 MUST ask before a sketch with linked instances is deleted, also when it goes with its part or, as an interface sketch, with its joint, naming the parts and their number, and offer Unlink all and delete, and Cancel.
C6: A-DOC-1 MUST on Unlink all and delete turn every instance into an independent copy and delete the source, as one undo step; the same MUST happen when the source goes with its part or its joint.
V1: Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.
