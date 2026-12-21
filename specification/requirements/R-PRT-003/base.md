---
id: R-PRT-003
title: Bed check
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 3
source: [F-PRT-1.C5, F-PRT-1.AC3]
constrained_by: [A-PRT-1, A-UI-1, M-PRT-1]
design: [SCR-PRINT-01.E6, SCR-PRINT-01.S2]
requires: [R-PRT-001]
hash: a11962c11e93
pins: [specification@0.12.6]
---

C1: A-PRT-1 MUST compare the bounding box of every body with the print process, in its chosen orientation and turned 0° or 90° about the vertical, with the chosen printer's build volume, and report it as fitting when every side is at most the volume's plus 0.01 mm.
C2: A-PRT-1 MUST report, for a body that does not fit, each axis that is exceeded and the excess in mm.
C3: A-PRT-1 MUST say "fits if turned" for a body that fails in its orientation and fits in another of the six axis-aligned orientations.
C4: A-PRT-1 MUST redo the check after every change of a body, its orientation, its process or the printer.
C5: A-UI-1 MUST show the result in the status bar of the Model and Print tabs, and outline every body that does not fit in red.
C6: A-UI-1 MUST offer "Split for printing" and "Orient" with every result that does not fit.
C7: A-PRT-1 MUST report "Pick a printer to check the bed" when the project has no printer.
V1: Bodies at, just under and just over the limit are classified correctly, and the line changes with the model.
<!-- file: TC-1.md -->
---
id: TC-1
title: Limits of the MK4
verifies: [C1, C2, C3]
---

GoogleTest, printer Prusa MK4 (250 × 210 × 220).

| Box (X × Y × Z) | Expected |
|---|---|
| 126 × 84 × 5 | fits |
| 250 × 210 × 220 | fits |
| 210 × 250 × 10 | fits (a quarter turn) |
| 294 × 84 × 5 | does not fit; X over by 44 |
| 100 × 100 × 240 | does not fit; Z over by 20; "fits if turned" |
| 260 × 260 × 260 | does not fit; X over by 10, Y over by 50, Z over by 40 |
<!-- file: TC-2.md -->
---
id: TC-2
title: The line follows the model
verifies: [C4, C5, C6]
---

Qt Test.

**Given** a baseplate of `plate_x` × `plate_y` cells of 42 mm, with plate_x = 3 and plate_y = 2 and the MK4,
**when** plate_x becomes 7,
**then** the line changes from "fits the Prusa MK4 (250 × 210)" to a red message with "44 mm" and the two actions, the body is outlined in red, and setting 3 again clears both.
<!-- file: TC-3.md -->
---
id: TC-3
title: No printer
verifies: [C7]
---

GoogleTest.

**Given** a project without a printer and one printed body,
**when** the check runs,
**then** the result is "Pick a printer to check the bed" and no body is flagged.
<!-- file: prose.md -->
**Requirement.** Every body that will be printed is compared with the printer's build volume, in the orientation chosen for it and turned a quarter turn if that helps. If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient; if standing it another way would do, it says "fits if turned". The check runs again after each change to the body, its orientation, its process or the printer. Without a printer it asks for one.

**Rationale.** The member should learn this while the part grows, not at the printer (SRC-25#p6). The comparison allows 0.01 mm of rounding (assumed). A body that would only fit diagonally is reported as too big; members can turn it by hand in the slicer.

**Verification.** GoogleTest on boxes of known size; Qt Test for the status line.
