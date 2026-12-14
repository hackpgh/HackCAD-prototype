---
id: SCR-MACH-01
title: Metal stock shelf
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-1]
satisfies: [F-MACH-1.AC1, F-MACH-1.AC3]
source: [SRC-16#p24]
hash: 83b2d2f5b595
pins: [definition@0.2.0]
---

E1: Shape buttons | — | "Flat bar", "Plate", "Round", "Square", "Tube", "Angle" with pictures
E2: Size list | the shape's sizes | inch and metric groups; the project's units first
E3: Alloy | — | "Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"
E4: Length | — | a field that takes a formula
S1: state no match: the search finds nothing → "No such size · Add your own"
S2: state error: the length is 0 or empty → red field, "Enter a length"
I1: drag a size into the view, or double-click it → a bar at the origin, its length ready to type
I2: "Use this stock" → sets it for the selected part, as for wood
A1: sizes are announced as "Flat bar, one quarter by two inches"
<!-- file: prose.md -->
Works like the lumber shelf, so members learn it once.
