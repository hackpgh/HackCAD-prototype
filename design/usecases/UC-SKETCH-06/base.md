---
id: UC-SKETCH-06
title: Dimension a bracket with a set angle
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-8]
realizes: [F-SKT-8.UC-1, F-SKT-8.UC-2]
satisfies: [F-SKT-8.AC1, F-SKT-8.AC2, F-SKT-8.AC3, F-SKT-8.AC4, F-SKT-8.AC6]
persona: all
screens: [SCR-SKETCH-04, SCR-SKETCH-01]
source: [SRC-18#p10, SRC-18#p16, SRC-18#p17, SRC-20#p7, SRC-23#p8]
maturity: draft
hash: bc0ca3fecfe6
pins: [definition@0.4.3, design@0.8.1]
---

G1: Place the intended angle and lengths, and read the sketch like a drawing.
P1: The bracket's outline is drawn.
T1: The member presses D, or clicks Dimension.
S1: Click the two lines that meet at the bend. Four ghost labels appear: 105° inside, 255° outside and 75° on either side.
S2: Move the mouse into the wanted angle. Its label turns bold; click to place it.
S3: Type =bend_angle and give it 105, or type a number. Press Enter.
S4: Click a line for a length, two points for a distance, or a circle for a diameter; type each value.
S5: Click Guided or Standard on the Dimensions switch at the bottom left to change how labels read (SCR-SKETCH-04).
X1: S2 — one line and then A → the angle to the horizontal.
X2: S3 — the wrong angle was placed → right-click it and choose Flip to 75° or Flip to 255°; nothing moves.
X3: S4 — the value is already fixed by the others → the conflict card offers to make it a reference, shown as (4.96).
X4: S4 — one of the two items is a slot → the distance goes to its centre line; click an edge of the slot to measure to that edge.
O1: The dimensions drive the sketch and are drawn outside it without overlaps.
<!-- file: prose.md -->
The four ghost angles are there because members most often get an angle wrong by measuring its neighbour.
