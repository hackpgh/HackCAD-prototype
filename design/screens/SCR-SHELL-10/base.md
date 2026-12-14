---
id: SCR-SHELL-10
title: Measure panel
status: active
version: 0.2.0
rev: 0
area: SHELL
maturity: draft
serves: [F-VIEW-7]
satisfies: [F-VIEW-7.AC1, F-VIEW-7.AC2, F-VIEW-7.AC3, F-VIEW-7.AC5]
over: SCR-SHELL-02
source: [SRC-18#p28, SRC-32]
hash: c55c91056c39
pins: [definition@0.3.0]
---

E1: Pick list | the first and second pick, by name, such as "Edge of Base" | each has a clear button; the next click fills the first empty place
E2: Main value | distance, angle, length or diameter, in the project's units | large; names what it is, such as "Distance" or "Diameter"
E3: More values | along X, Y and Z; centre to centre; radius; the angle's other side | only those that apply to the picks
E4: "Copy" button beside each value | the value with its unit | puts it on the clipboard
E5: Measurement line in the viewport | the two nearest points, or the arc of the angle, with the value on a label | grey like a reference dimension; always drawn in front of the model
E6: "Clear" and "Done" buttons | — | Clear empties both picks; Done closes the tool
S1: state empty: nothing picked → "Click a point, edge or face"
S2: state one pick: → its own size, and "Click a second thing to measure between them"
S3: state two picks: → the value between them
S4: state touching: the distance is 0 → "Touching", or "Overlapping" when the bodies share space
S5: state geometry gone: the model changed and a pick no longer exists → that pick is cleared and the panel says "The picked edge is gone"
I1: entry: Measure in the toolbar's Check group, View ▸ Measure, "Measure" in command search, or Shift+M
I2: pointing at geometry highlights it; points are preferred to edges and edges to faces
I3: a click after two picks starts a new measurement with that pick
I4: clicking a picked thing again removes it
I5: Esc clears the picks; a second Esc closes the tool
I6: orbit, pan, zoom, section and display modes work while measuring
A1: each new value is announced to screen readers with its name and unit
A2: Tab reaches every value and Copy button
<!-- file: prose.md -->
A small panel that reads sizes from the model. Values look like reference dimensions, so they are not mistaken for numbers that drive the model. The exact strings, the Copy button and the Shift+M key are assumed; the reference guide gives the key as M, which is already Joint.
