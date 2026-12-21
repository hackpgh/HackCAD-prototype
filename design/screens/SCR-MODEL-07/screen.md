---
id: SCR-MODEL-07
title: Shell and Draft
status: active
version: 0.15.6
rev: 2
area: MODEL
maturity: draft
serves: [F-FEAT-4]
satisfies: [F-FEAT-4.AC1, F-FEAT-4.AC2, F-FEAT-4.AC4, F-FEAT-4.AC6]
source: [SRC-18#p25, SRC-18#p33, SRC-22#p10, SRC-24#p7, SRC-25#p8]
hash: 1d60ccce3d99
pins: [definition@0.10.2, design@0.15.10]
---

E1: Wall | value | accepts =name.
E2: Faces to open | picked faces | "1 face".
E3: Side | Inside or Outside | Inside by default.
E4: Layers | 1, or "2: outer + liner" | 2 adds Gap, Liner and Ribs (number).
E5: Section preview | drawing in the panel of the body cut through its middle, seen from the front | shows the wall, the gap and the liner with their sizes; the 3D view is not changed.
E6: Draft faces | picked faces | Draft only.
E7: Angle | value, default 2° | Draft only.
E8: Pull direction | arrow on a picked face or plane | Draft only; click it to turn it round.
S1: no face picked for Shell: with a body selected the ghost is a closed hollow body; the hint is "Click the faces to leave open".
S2: wall too thick: red ghost, the face of the thinnest place outlined in red, and the panel says why, as "Wall too thick here: 3 mm on both sides needs 6 mm, where the body is 5 mm across. Try 2.4 mm."
S3: draft not possible on a face: that face is outlined in red, and the panel says "This face cannot lean against the pull direction: <face>".
I1: entry: Shell or Draft on the toolbar with a body or faces selected.
I2: closing the panel leaves the view as it was: the section is drawn in the panel, not in the view.
A1: layer sizes are also listed as text under the section.
