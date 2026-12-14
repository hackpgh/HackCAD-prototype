---
id: SCR-MODEL-07
title: Shell and Draft
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-4]
satisfies: [F-FEAT-4.AC1, F-FEAT-4.AC2, F-FEAT-4.AC4, F-FEAT-4.AC6]
source: [SRC-18#p25, SRC-18#p33, SRC-22#p10, SRC-24#p7, SRC-25#p8]
hash: 4a7cb017cf51
pins: [definition@0.2.0]
---

E1: Wall | value | accepts =name.
E2: Faces to open | picked faces | "1 face".
E3: Side | Inside or Outside | Inside by default.
E4: Layers | 1, or "2: outer + liner" | 2 adds Gap, Liner and Ribs (number).
E5: Section preview | cut view that opens by itself | shows the wall, the gap and the liner with their sizes.
E6: Draft faces | picked faces | Draft only.
E7: Angle | value, default 2° | Draft only.
E8: Pull direction | arrow on a picked face or plane | Draft only; click it to turn it round.
S1: nothing picked for Shell: the ghost is a closed hollow body, with the hint "Click the faces to leave open".
S2: wall too thick: red ghost, the thinnest place marked, "Wall too thick here · Try 2.4 mm".
S3: draft not possible on a face: that face is red, "This face cannot lean this way".
I1: entry: Shell or Draft on the toolbar with a body or faces selected.
I2: closing the panel restores the view that was there before the section opened.
A1: layer sizes are also listed as text under the section.
<!-- file: prose.md -->
The section opens on its own because a hollow body looks solid from outside.
