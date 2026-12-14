---
id: SCR-WOOD-06
title: Turning profile
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-5]
satisfies: [F-WOOD-5.AC1, F-WOOD-5.AC2]
source: [SRC-26#p6, SRC-26#p7]
hash: dd6de433ad5b
pins: [definition@0.2.0]
---

E1: Centre line | the blank's axis | dash-dot line; the sketch stays on one side of it
E2: Mirrored ghost | the drawn half | the other half, faint and dashed
E3: Diameter dimensions | stations | "Ø1 1/2" to the outline, and the distance from the top
E4: Keep square above | — | a station, such as "5"; empty means round all over
E5: Revolve leg | — | button
S1: state open outline: → "Close the outline at the centre line" with the gap marked
S2: state too thick: a diameter is larger than the blank → red dimension and "The blank is 2 1/4 in"
S3: state crosses the axis: → the crossing part is red, "Stay on one side of the centre line"
I1: entry: click a face of the blank ▸ "Sketch" ▸ "Turning profile"
I2: D, then a point of the outline → a diameter and its station
I3: Revolve leg → commits and returns to 3D
A1: each dimension is announced as "Diameter 1 1/2 inches at 6 inches from the top"
<!-- file: prose.md -->
A sketch with a lathe's habits: an axis, diameters and stations.
