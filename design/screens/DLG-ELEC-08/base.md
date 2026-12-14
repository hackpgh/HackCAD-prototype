---
id: DLG-ELEC-08
title: Measure my display
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p16, SRC-15#p28, SRC-18#p38]
serves: [F-ELEC-7]
satisfies: [F-ELEC-7.AC5, F-ELEC-7.AC6]
maturity: draft
hash: d1eb7f308f9e
pins: [definition@0.2.0]
---

E1: Picture | the display with the distance to measure marked | changes with each step
E2: Step fields | module width, module height, thickness, picture width, picture height, distance from the module's left edge to the picture, distance from its top edge to the picture | one field per step with a one-line hint on how to hold the callipers
E3: Offset | worked out from the steps | "The picture is 2.1 mm right of centre and 1.4 mm above it."
E4: Name | "My display" | saved in the member's own library
S1: state picture larger than the module: → "The picture can't be wider than the module (121 mm)."
S2: state picture outside the module: → "These numbers put the picture 3 mm past the right edge."
I1: entry: Measure my display on the Boards shelf, or in the Cutout tool when the display has no picture data
I2: Enter moves to the next measurement; Back returns
I3: exit: Save adds the display to the library and places it
A1: each step's hint is announced with its field
<!-- file: prose.md -->
This guide asks for seven calliper readings, one at a time, and saves the display as a library part whose picture area is known.
