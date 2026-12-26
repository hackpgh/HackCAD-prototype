---
id: F-SKT-7
title: Corners panel
status: active
version: 0.5.1
rev: 1
page: FEAT.SKT
slot: features
order: 7
source: [SRC-15#p15, SRC-15#p40, SRC-18#p12, SRC-18#p14, SRC-18#p15, SRC-18#p16, SRC-22#p6, SRC-24#p4, SRC-25#p4]
requires: [F-SKT-3, F-SKT-8, F-PRM-1]
hash: 3452c777f915
pins: [definition@0.12.1]
refs: [F-FEAT-3, UC-1]
---

G1: A member can round corners one at a time, in pairs or all together, and change them later, without rebuilding the shape.
C1: Must: set each corner of a closed shape to round, chamfer or sharp (SK-9).
C2: Must: group corners so that a group always shares one value, with presets All the same, Top / bottom, Left / right, Diagonals and Each its own (SK-9).
C3: Must: split one corner from its group, make corners equal, and move a corner to another group (SK-9).
C4: Must: accept a number, a parameter or a formula as a group's value (SK-9).
C5: Must: when a value is too large for its side, refuse it, keep the value in force, and offer the largest value that fits.
AC1: A 240 × 105 mm rectangle with all corners at r_corner = 12 has four 12 mm rounds that change together (UC-1). (SRC-18#p15, steps 1–2)
AC2: Choosing Top / bottom and giving the bottom r_grip = 30 changes the bottom two corners and leaves the top two at 12 (UC-1). (SRC-18#p15, steps 3–4)
AC3: The top-right corner is set to 4 on its own while the top-left stays at r_corner (UC-1). (SRC-18#p15, step 5)
AC4: Two 60 mm corners on a 105 mm side are refused with "Too large: the corners take more than their side", the 12 mm already set stays, and a button "Largest that fits: 52.5" sets 52.5 mm in one click (UC-1).
AC5: A plate's top pair is r_top = 30 and its bottom pair r_bot = 10 (UC-1). (SRC-22#p6, step 4)
AC6: One corner of each group shows the value, and the group's other corners show that they are equal to it (UC-1). (SRC-24#p4, step 3)
N1: Edge groups on solid bodies use the same idea and belong to F-FEAT-3.
