---
id: SCR-WOOD-06
title: Turning profile
status: active
version: pending
rev: 2
maturity: draft
area: WOOD
serves: [F-WOOD-5]
satisfies: [F-WOOD-5.AC1, F-WOOD-5.AC2]
source: [SRC-26#p6, SRC-26#p7]
hash: 648bc2d1942f
pins: [definition@0.12.3]
---

E1: Centre line | the blank's axis | dash-dot line; the sketch stays on one side of it
E2: Mirrored ghost | the drawn half | the other half, faint and dashed
E3: Diameter dimensions | stations | "Ø1 1/2" to the outline, and the distance from the top
E4: Keep square above | — | a station, such as "5"; empty means round all over
E5: Revolve leg | — | button
S1: state open outline: → "Close the outline at the centre line" with the gap marked
S2: state too thick: a diameter is larger than the blank → red dimension and "The blank is 2 1/4 in"
S3: state crosses the axis: → the crossing part is red, "Stay on one side of the centre line"
S4: state no way to turn it: the outline begins below the square top, the square top is as long as the blank, or a curve is no line or arc → the sentence that says what to change, such as "The outline starts 5 in from the top. Draw it up to 4 in, or keep the blank square down to 5 in"; all sentences of S1 to S4 that hold stand above Revolve leg, which is off
I1: entry: click a face of the blank ▸ "Sketch" ▸ "Turning profile", or the tool "Turning profile" in the woodworking toolbar, which asks for a long side of a square blank; opening the step of a turned part opens the sketch again
I2: D, then a point of the outline → a diameter, and then the field for its station, which Esc leaves out
I3: Revolve leg → commits and returns to 3D; for a part that is turned already only the field changes it, at once
A1: each dimension that Tab chooses is announced as "Diameter 1 1/2 inches at 6 inches from the top"
