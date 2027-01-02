---
id: R-ELEC-038
title: Display picture area and Measure my display
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 38
source: [F-ELEC-7.C5, F-ELEC-7.AC5, F-ELEC-7.AC6, SRC-15#p28, SRC-19#p16]
requires: [R-ELEC-023]
constrained_by: [A-LIB-1, A-EVAL-1, A-UI-1]
design: [DLG-ELEC-04.E7, DLG-ELEC-04.E11, DLG-ELEC-04.S7, SCR-LIB-01.E7, DLG-ELEC-08.E1, DLG-ELEC-08.E2, DLG-ELEC-08.E3, DLG-ELEC-08.E4, DLG-ELEC-08.S1, DLG-ELEC-08.S2, DLG-ELEC-08.I1, DLG-ELEC-08.I2, DLG-ELEC-08.I3, DLG-ELEC-08.A1]
hash: dcdb4590609f
pins: [specification@0.21.4]
refs: [A-EVAL-1, A-LIB-1, A-UI-1]
---

C1: A-LIB-1 MUST give every display part the width and height of its picture area and the offset of its centre from the display's centre; a display whose offset no drawing of its maker gives is not in the built-in library.
C2: A-EVAL-1 MUST centre a window that is cut from a display on the picture area, with that area's size.
C3: A-UI-1 MUST offer Measure my display, which asks for the display's width, height and thickness, the width and height of its picture, and the distances from the display's left and top edges to the picture, one at a time.
C4: A-LIB-1 MUST work out the offset as left distance + half the picture width − half the display's width, and in the same way upwards from the top distance.
C5: A-UI-1 MUST refuse readings in which the picture is larger than the display or reaches beyond its edge, with the amount.
C6: A-LIB-1 MUST save the measured display in the member's library as a display part with the source "Measured by me" and the date, and add it to the open project.
C7: A-EVAL-1 MUST cut with Cutout, set to Displays, one window per ticked display of a board, module or mounting plate, wider and higher than the picture by the clearance, 0 to start, in one feature that follows the displays; cutouts for controls and ports that were saved before stay as they are.
C8: A-UI-1 MUST offer Measure my display in the library on the shelf Boards and in Cutout when it is set to Displays.
V1: A 121 × 76 mm display with a 108 × 65 mm picture, 8.6 mm from the left and 4.1 mm from the top, has an offset of 2.1 mm to the right and 1.4 mm up.
