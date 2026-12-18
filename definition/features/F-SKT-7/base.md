---
id: F-SKT-7
title: Corners panel
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 7
source: [SRC-15#p15, SRC-15#p40, SRC-18#p12, SRC-18#p14, SRC-18#p15, SRC-18#p16, SRC-22#p6, SRC-24#p4, SRC-25#p4]
requires: [F-SKT-3, F-SKT-8, F-PRM-1]
hash: 5d40a98db6f9
pins: [definition@0.4.4]
---

G1: A member can round corners one at a time, in pairs or all together, and change them later, without rebuilding the shape.
C1: Must: set each corner of a closed shape to round, chamfer or sharp (SK-9).
C2: Must: group corners so that a group always shares one value, with presets All the same, Top / bottom, Left / right, Diagonals and Each its own (SK-9).
C3: Must: split one corner from its group, make corners equal, and move a corner to another group (SK-9).
C4: Must: accept a number, a parameter or a formula as a group's value (SK-9).
C5: Must: when a value is too large for its side, show the largest value that fits.
AC1: A 240 × 105 mm rectangle with all corners at r_corner = 12 has four 12 mm rounds that change together (UC-1). (SRC-18#p15, steps 1–2)
AC2: Choosing Top / bottom and giving the bottom r_grip = 30 changes the bottom two corners and leaves the top two at 12 (UC-1). (SRC-18#p15, steps 3–4)
AC3: The top-right corner is set to 4 on its own while the top-left stays at r_corner (UC-1). (SRC-18#p15, step 5)
AC4: Two 60 mm corners on a 105 mm side are refused with "Largest that fits: 52.5" (UC-1).
AC5: A plate's top pair is r_top = 30 and its bottom pair r_bot = 10 (UC-1). (SRC-22#p6, step 4)
AC6: One corner of each group shows the value, and the group's other corners show that they are equal to it (UC-1). (SRC-24#p4, step 3)
N1: Edge groups on solid bodies use the same idea and belong to F-FEAT-3.
<!-- file: prose.md -->
**Problem.** A case with gentle top corners, big grip corners and one tight corner is the kind of shape where members end up deleting fillets and starting again.

**Change.** Every closed shape offers its corners as a set. Corners in one group share a letter, a colour and one value, so they can never drift apart. Presets group them all the same, top and bottom, left and right, by diagonals, or each on its own. One corner can be broken out, corners can be made equal again, and each group can be round, chamfered or sharp.

A value can be a number, a parameter or a formula. When a radius is too big for its side, HackCAD says what the largest fitting value is, for example 52.5 for two corners on a 105 mm side.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Give a case outline its corners
---

**Actor.** A member shaping an enclosure, plate or lid.

**Precondition.** The outline is closed.

**Goal.** Set different corner sizes for different pairs, and be able to change them later.

**Outcome.** Each group has its own named or typed value, equal corners stay equal, and no other size has moved.
