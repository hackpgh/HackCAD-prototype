---
id: F-SKT-10
title: "Sketch reuse: Sketches panel, Copy, reference overlays"
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 10
source: [SRC-15#p30, SRC-15#p33, SRC-15#p46, SRC-16#p7, SRC-16#p30, SRC-18#p21, SRC-18#p22, SRC-28#p8]
requires: [F-SKT-1, F-SKT-3, F-HIST-3]
hash: 5111f973ff94
pins: [definition@0.11.1]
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
N1: The sketch library shelves (UF-91) are planned for V1.1. Linked copies belong to F-SKT-11.
N2: Listing references in the viewport's status block belongs to F-VIEW-5; references on boards belong to F-ELEC-5.
<!-- file: prose.md -->
**Problem.** The same hole pattern or opening is needed on two parts. Redrawing it invites mistakes, and in other programs a copied sketch is hard to move and may become part of the model without warning.

**Change.** One list shows every sketch in the project with its picture, its part and its use count. A sketch can be used again as an independent copy that is placed like a library part: pick a face, pick an anchor, then drag, turn in 90° steps or mirror.

When a sketch is brought into the one being edited, HackCAD always asks what is meant. "Add to this sketch" copies the lines to edit. "Show as reference" shows them in violet dashes labelled REF, to line up with but never part of the sketch.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Start from a shape that already exists
---

**Actor.** A member who needs a shape drawn earlier in the project.

**Precondition.** The project has at least one other sketch.

**Goal.** Find it and place a copy where it is needed.

**Outcome.** An independent copy sits on the chosen face at the chosen anchor and can be changed freely.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Line a part up with another part's openings
---

**Actor.** A member fitting a board to a case, or a lid to a box.

**Precondition.** A sketch is open, and the other part's sketch exists.

**Goal.** See and use the other shape without copying it.

**Outcome.** The member's geometry is constrained to the reference, and nothing of the reference is in the sketch or its exports.
