---
id: R-ELEC-038
title: Display picture area and Measure my display
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 38
source: [F-ELEC-7.C5, F-ELEC-7.AC5, F-ELEC-7.AC6, SRC-15#p28, SRC-19#p16]
requires: [R-ELEC-023]
constrained_by: [A-LIB-1, A-EVAL-1, A-UI-1]
design: [DLG-ELEC-08.E1, DLG-ELEC-08.E2, DLG-ELEC-08.E3, DLG-ELEC-08.E4, DLG-ELEC-08.S1, DLG-ELEC-08.S2, DLG-ELEC-08.I1, DLG-ELEC-08.I2, DLG-ELEC-08.I3, DLG-ELEC-08.A1]
hash: 681d94d4d90f
pins: [specification@0.19.16]
---

C1: A-LIB-1 MUST give every display part the width and height of its picture area and the offset of its centre from the module's centre.
C2: A-EVAL-1 MUST centre a window that is cut from a display on the picture area, with that area's size.
C3: A-UI-1 MUST offer Measure my display, which asks for module width, height and thickness, picture width and height, and the distances from the module's left and top edges to the picture, one at a time.
C4: A-LIB-1 MUST work out the offset as left distance + half the picture width − half the module width, and in the same way upwards from the top distance.
C5: A-UI-1 MUST refuse readings in which the picture is larger than the module or reaches beyond its edge, with the amount.
C6: A-LIB-1 MUST save the measured display in the member's library as a display part with the source "measured".
V1: A 121 × 76 mm module with a 108 × 65 mm picture, 8.6 mm from the left and 4.1 mm from the top, has an offset of 2.1 mm to the right and 1.4 mm up.
