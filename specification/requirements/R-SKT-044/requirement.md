---
id: R-SKT-044
title: Links cannot loop, and shared sketches are not deleted by accident
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 44
source: [F-SKT-11.C3, F-SKT-11.AC3, F-SKT-11.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-043]
design: [SCR-SKETCH-06.S3, SCR-SKETCH-06.S4]
hash: 5909a7124d8c
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST refuse a link whose source depends, through any chain of features, on the part and step where the instance would go.
C2: A-EVAL-1 MUST return the reason as a sentence that names one chain, such as "This would make a loop: Sketch 4 is built from Plate".
C3: A-UI-1 MUST show a sketch that would loop in grey for Linked, with the reason on hover, and keep Copy available.
C4: A-EVAL-1 MUST refuse a history reorder that would make an existing link loop, with the same kind of reason.
C5: A-UI-1 MUST ask before a sketch with linked instances is deleted, naming the number of parts, and offer Unlink all and delete, and Cancel.
C6: A-DOC-1 MUST on Unlink all and delete turn every instance into an independent copy and delete the source, as one undo step.
V1: Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.
