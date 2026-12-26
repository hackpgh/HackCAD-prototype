---
id: F-LIB-2
title: Insert as Reference, Part or Footprint
status: active
version: 0.2.0
rev: 0
page: FEAT.LIB
slot: features
order: 2
requires: [F-LIB-1, F-FEAT-5, F-FEAT-6]
source: [SRC-15#p10, SRC-15#p18, SRC-15#p23, SRC-15#p25, SRC-15#p37, SRC-15#p51, SRC-16#p14, SRC-16#p15, SRC-20#p7, SRC-23#p4, SRC-23#p5, SRC-23#p10, SRC-25#p12, SRC-27#p11]
hash: aa487f33477e
pins: [definition@0.11.2]
---

G1: A member drops a real part into a design, it snaps into place, and the design gets the holes that the part needs.
C1: A library part is inserted as a reference to design around, as a part of the project, or as a footprint that also cuts what it needs into the part it sits on (Must, LB-2).
C2: While it is dragged, the part finds matching holes, axes and faces and snaps to them.
C3: When it is dropped, HackCAD proposes how the two are joined; the member accepts or looks at the next option.
C4: The cut a footprint will make is visible while dragging, and the tree always shows which way a part was inserted (Should, UF-06).
C5: The space's machines can be inserted as references that include how far they travel (Should, UF-04).
C6: Repeating an inserted part repeats the holes it cut.
AC1: A motor dragged to a bracket as a footprint shows the bore and the four mounting holes as targets, and cuts the missing ones when accepted (UC-1) (SRC-15#p37).
AC2: T-track inserted as a footprint cuts a slot of its own width, and the slot's dimension goes to its centre line (UC-1) (SRC-20#p7, step 5).
AC3: A 6 × 2 mm magnet inserted as a footprint under a foot cuts a press-fit hole; repeating it gives eight holes under a 2 × 1 bin (UC-1) (SRC-25#p12, step 11).
AC4: Four wheels repeated 2 × 2, 80 mm apart, cut four M5 holes in the carriage (UC-1) (SRC-27#p11, step 10).
AC5: A reference part appears in neither the parts list nor any export; a footprint appears in the parts list, and only its holes in the exports (UC-2) (SRC-15#p51).
AC6: The Shapeoko 3 XL inserted as a reference shows its travel envelope (UC-2) (SRC-23#p5, step 3).
AC7: Moving a footprint part moves its holes (UC-1) (SRC-23#p10, step 9).
<!-- file: prose.md -->
**Problem.** Placing a motor means modelling the motor, its bore and its four holes, and moving five things when the motor moves.

**Change.** A library part is inserted in one of three ways. A reference is a ghost to design around. A part belongs to the project and to its parts list. A footprint also cuts its holes, pockets or slots into whatever it sits on, and the cut follows the part. Parts snap to matching geometry and propose how they join, so members rarely type positions. Machines of the space can be inserted with their travel, to check that a stand clears them.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Insert a part that cuts its own holes
---

**Actor:** any member.

**Precondition:** a body with a face to mount on.

**Goal:** the part in place and the host ready for it.

**Outcome:** the part is joined to the host and the host has the holes; both follow later changes.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Design around something that will not be made
---

**Actor:** a member fitting a stand or a case around existing hardware.

**Precondition:** the hardware is in the library or can be described as a box.

**Goal:** check space and clearance without it entering the parts list.

**Outcome:** the hardware is visible as a reference and is never exported or listed.
