---
id: R-ELEC-029
title: Case outline ghost and Place from case
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 29
source: [F-ELEC-5.C5, F-ELEC-5.C6, F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9, SRC-15#p32, SRC-19#p7, SRC-28#p19]
requires: [R-ELEC-008]
constrained_by: [A-ELEC-1, A-ASM-1, A-SOLV-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-02.E12, SCR-ELEC-02.E13, SCR-ELEC-02.I9, SCR-ELEC-02.I10]
hash: 5afbfa1b92a1
pins: [specification@0.21.4]
---

C1: A-REND-1 MUST show the outline of the project's case around the board in Board view as a violet dashed reference labelled REF, or, before a case exists, an outline 10 mm outside the board.
C2: A-ELEC-1 MUST keep this outline out of the board's copper, exports and snapshot.
C3: A-ASM-1 MUST position the selected part from a picked opening of the case: centred on it for a window, and concentric with it for a round hole, as a positioning constraint (F-ASM-4) that is linked to the opening.
C4: A-SOLV-1 MUST keep the part aligned with the opening when the case changes.
C5: A-ASM-1 MUST record for each relation between a part and the case which side drives, starting with the one that existed first, and reverse it on request: Case → Part positions the part, Part → Case positions the opening.
C6: A-ASM-1 MUST refuse a relation or a reversal that would make a part and the case depend on each other, with `drive_cycle` and both names, and change nothing.
C7: A-UI-1 MUST show the direction on the constraint's chip as "Case → Part" or "Part → Case", with a click on the arrow to reverse it.
V1: A display placed from the case's window stays centred when the window is moved by 5 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Following in both directions
verifies: [C3, C4, C5]
---

GoogleTest.
Given a case with a 110 × 66 mm window and a display on a board, when the display is placed from the window, then the centres agree to within 0.001 mm and the direction is Case → Part.
When the window is moved by 5 mm, then the display has moved by 5 mm.
When the direction is reversed and the display moved by 3 mm, then the window has moved by 3 mm.
Given a round opening and a switch, then the axes of both are the same.
<!-- file: TC-2.md -->
---
id: TC-2
title: No loops
verifies: [C6]
---

GoogleTest.
Given a case width that follows the display's position (Part → Case), when the display is placed from a window that depends on that width, then the result is `drive_cycle` with both names and nothing has changed.
<!-- file: TC-3.md -->
---
id: TC-3
title: Ghost and chip (S6 step 4)
verifies: [C1, C2, C7]
---

Qt Test.
Given a 220 × 88 mm board in a project without a case, then the Board view shows a 240 × 108 mm dashed outline labelled REF, and the board's snapshot is the same as without it.
When a display is selected, Place from case and the window are clicked, then its chip reads "Case → Part"; a click on the arrow makes it "Part → Case".
<!-- file: prose.md -->
**Requirement.** While parts are placed on a board, the outline of the case is shown around it as a violet dashed reference, so the member can judge where hands and edges will be. Before there is a case, an outline 10 mm outside the board stands in. It is only a guide and never becomes part of the board.

Place from case positions a part from the case. The member selects the display and clicks the screen window, and the display is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and automatic layout leaves it alone.

Each such relation has a driving side, shown on its chip. "Case → Part" means that the opening positions the part. "Part → Case" means that the part positions the opening. The side that existed first drives. A click on the arrow reverses it. A choice that would make both depend on each other is refused with both names.

**Rationale.** Controls had to be placed before the case could be seen, which was a high-severity problem (UF-55). Place from case is the shortest way to "the screen and buttons line up with the case" (SRC-28#p19). The stand-in outline uses the tutorial's 10 mm offset (SRC-19#p12), which makes 240 × 108 mm for this board; the tutorial's text says 240 × 105 mm, which does not add up.

**Verification.** Core tests move openings and parts in both directions and try a loop. A shell test places a display from a window.
