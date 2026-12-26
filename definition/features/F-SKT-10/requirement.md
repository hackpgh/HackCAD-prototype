---
id: F-SKT-10
title: "Sketch reuse: Sketches panel, Copy, reference overlays"
status: active
version: 0.12.1
rev: 1
page: FEAT.SKT
slot: features
order: 10
source: [SRC-15#p30, SRC-15#p33, SRC-15#p46, SRC-16#p7, SRC-16#p30, SRC-18#p21, SRC-18#p22, SRC-28#p8]
requires: [F-SKT-1, F-SKT-3, F-HIST-3]
hash: 8c232e872ea1
pins: [definition@0.11.1]
refs: [F-ELEC-5, F-SKT-11, F-VIEW-5, UC-1, UC-2]
---

G1: A member can find any sketch in the project and use it again, without it silently becoming part of something.
C1: Should: list every sketch in the project with a picture, its part, and how often it is used, with filters (UF-87).
C2: Should: use a sketch again as an independent copy, placed on a face by an anchor point and then moved, turned in 90° steps or mirrored (UF-88).
C3: Must: make the member choose between adding a sketch's lines to the open sketch and only showing them as a reference (UF-108).
C4: Must: allow geometry to line up with and be constrained to a reference, which never becomes part of the sketch (UF-108).
C5: Must: allow a reference to be turned into editable lines in the sketch (UF-108).
AC1: A project with five sketches in two parts lists all five, and filtering by one part lists only that part's (UC-1).
AC2: A copied sketch placed on another face, turned 90° and mirrored can be edited, and the original does not change (UC-1).
AC3: Bringing a sketch into an open sketch always asks which of the two is meant; nothing is added before the choice (UC-2).
AC4: A reference is visibly different from the sketch's own lines, is labelled REF, makes no region and appears in no export (UC-2). (SRC-16#p30, steps 1–2)
AC5: A circle constrained to the centre of a referenced opening moves when the referenced sketch changes (UC-2).
AC6: A reference that would make a loop is refused with the reason, and a reference whose source is gone stays and is marked (UC-2).
N1: The sketch library shelves (UF-91) are planned for V1.1. Linked copies belong to F-SKT-11.
N2: Listing references in the viewport's status block belongs to F-VIEW-5; references on boards belong to F-ELEC-5.
