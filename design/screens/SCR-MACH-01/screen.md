---
id: SCR-MACH-01
title: Metal stock shelf
status: active
version: 0.17.4
rev: 2
maturity: draft
area: MACH
serves: [F-MACH-1]
satisfies: [F-MACH-1.AC1, F-MACH-1.AC3]
source: [SRC-16#p24]
hash: f6e62dc0e8d6
pins: [definition@0.12.4, design@0.17.4]
---

E1: Shape buttons | — | "Flat bar", "Plate", "Round", "Square", "Tube", "Angle" with pictures
E2: Size list | the shape's sizes | inch and metric groups, each in one block; the units of the project first; a ✓ after the one in use
E3: Alloy | what the source of the size sells | such as "Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"; every known alloy for a size of the space or of one's own
E4: Length | — | in the properties of the tool Metal bar: a field that takes a formula; under it Width, for a plate only
S1: state no match: the search finds nothing → "No such size · Add your own"
S2: state error: the length is 0 or empty → red field, "Enter a length"; for a plate also "Enter a width"
I1: drag a size into the view, or double-click it → the tool Metal bar with a bar at the origin, beside what is there when there is something, its length ready to type
I2: "Use this stock" → sets it for the selected part, as for wood; with nothing selected → the same as I1
A1: sizes are announced as "Flat bar, one quarter by two inches"
