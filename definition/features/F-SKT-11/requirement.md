---
id: F-SKT-11
title: Linked and interface sketches
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 11
source: [SRC-15#p31, SRC-15#p46, SRC-15#p48, SRC-18#p21, SRC-18#p22, SRC-18#p37, SRC-28#p8, SRC-28#p9]
requires: [F-SKT-10, F-FEAT-8]
hash: 48c6b5e23d67
pins: [definition@0.10.2]
---

G1: Shapes shared between parts are drawn once, so the parts always match.
C1: Should: use a sketch as a linked, read-only instance that follows its source (UF-89).
C2: Should: show where a linked sketch comes from and how many parts a change to the source affects, and let it be unlinked (UF-89).
C3: Should: refuse a link that would make a loop, with the reason (UF-89).
C4: Must: draw the shape of a join between two parts once, owned by the joint, added to one part and cut from the other with a fit clearance per side (UF-90).
AC1: Editing a hole pattern that three parts link to changes the holes in all three, and the member is told "Changes affect 3 parts" before editing (UC-1).
AC2: Unlinking an instance leaves its shape unchanged, and it no longer follows the source (UC-1).
AC3: A sketch that would link back to its own part's later steps cannot be chosen, and the reason is given (UC-1).
AC4: Deleting a sketch that other parts link to asks first and offers to unlink them all and delete (UC-1).
AC5: With a dovetail drawn once and a clearance of 0.2 mm per side, one part has the dovetail and the other a slot 0.2 mm larger on each side; changing the shape changes both (UC-2).
N1: The joint itself is F-ASM-2, built in the same stage (S12). Fit values are F-FEAT-8.
