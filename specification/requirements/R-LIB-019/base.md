---
id: R-LIB-019
title: Bring a library part's shape into the open sketch
status: active
version: 0.21.0
rev: 0
page: REQ.LIB
slot: reqs
order: 19
hash: c8ec7f1f0564
source: [F-SKT-13.C1, F-SKT-13.C2, F-SKT-13.C3, F-SKT-13.C5, F-SKT-13.C6, F-SKT-13.C7, F-SKT-13.AC3, F-SKT-13.AC5, F-SKT-13.AC6, F-SKT-13.AC7, SRC-44]
constrained_by: [A-DOC-1, A-FILE-1, A-LIB-1, A-UI-1, M-SKT-1]
requires: [R-LIB-018, R-LIB-002, R-SKT-039, R-SKT-040, R-SKT-041]
design: [SCR-LIB-01.E9, SCR-LIB-01.S6, SCR-LIB-01.I5, DLG-SKETCH-05.E3, DLG-SKETCH-05.S3, DLG-SKETCH-05.I3, UC-SKETCH-11]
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
V1: A nut and a motor are brought into a sketch by both routes, as a copy and as a reference, and the sketch, the tree, the parts list and an export are read.
<!-- file: TC-1.md -->
---
id: TC-1
title: A nut pocket from the library rail
verifies: [C1, C4, C7, C8, C9]
---

Framework: Qt Test.

**Given** a sketch open on the top face of a printed box, and the details of the metric hex nut with M3 chosen.

**When** Top and Add to this sketch are clicked, the canvas is clicked at (10, 5), the sketch is finished and its region cut 2.4 mm deep; the sketch is opened again; undo is pressed until the shape is gone.

**Then** a hexagon 5.5 mm across its flats is centred at (10, 5), shaded and with its rules in the list; the cut leaves a hexagonal pocket; the tree has no new part and the parts list no nut; adding the shape was one undo step; before the sketch was finished the details still had M3 and Top.
<!-- file: TC-2.md -->
---
id: TC-2
title: A card dropped on the sketch, as a reference
verifies: [C2, C5, C6, C10]
---

Framework: Qt Test.

**Given** an open sketch, and the card of the NEMA 17 motor.

**When** the card is dropped on the canvas, With inner edges ticked, Show as reference chosen and the shape placed; the project is saved and opened with a library that lacks the motor.

**Then** the chooser is open with the sides above the two choices and nothing is added before a choice; the reference is violet and dashed, is listed under References by the part, its size and its side, bounds no region and is not in a DXF export; it is still there after opening; a side without a shape is grey with its reason.
<!-- file: TC-3.md -->
---
id: TC-3
title: Turning, mirroring and Esc
verifies: [C3]
---

Framework: Qt Test.

**Given** an open sketch with a drawn point at (20, 0), and a V-slot rail, whose outline from the front is not symmetric after a turn.

**When** Add to this sketch is clicked, R is pressed once and M once, the pointer goes near the drawn point and Enter is pressed; the same is begun again and Esc pressed.

**Then** the shape lies turned by 90° and mirrored with its middle exactly on (20, 0); after Esc the sketch is as before and has no new undo step.
<!-- file: prose.md -->
**Requirement.** With a sketch open, the details of a library part offer its shape, seen from three sides, in place of inserting it. The member adds it to the sketch as lines that can be edited, or shows it as a reference, and places it with the pointer. Dropping a card on the canvas asks the same two questions. The part itself does not come into the project.

**Rationale.** A pocket for a nut or an opening for a module needs the shape of the part, not the part (SRC-44). The question of copy or reference is the one that sketches already ask, so there is one thing to learn. A copy does not follow the library, because a cutout that changed by itself after a library update would be a surprise.

**Verification.** Both routes are walked in the window.

- TC-1 (Qt Test): A nut pocket from the library rail.
- TC-2 (Qt Test): A card dropped on the sketch, as a reference.
- TC-3 (Qt Test): Turning, mirroring and Esc.
