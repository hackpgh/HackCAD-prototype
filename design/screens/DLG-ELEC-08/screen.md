---
id: DLG-ELEC-08
title: Measure my display
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-19#p16, SRC-15#p28, SRC-18#p38]
serves: [F-ELEC-7]
satisfies: [F-ELEC-7.AC5, F-ELEC-7.AC6]
maturity: draft
hash: e8f8a16d9f4f
pins: [definition@0.12.4]
---

E1: Picture | the display with the distance to measure marked | changes with each step
E2: Step fields | "Display width", "Display height", "Thickness", "Picture width", "Picture height", "Left edge to picture", "Top edge to picture" | one field per step with a hint on how to hold the callipers; the readings already taken stand above it with a tick and change with a click
E3: Offset | worked out from the steps; before the last one it says that it will be there then | "The picture is 2.1 mm right of centre and 1.4 mm above it."
E4: Name | "My display" | the name in the member's own library; a name that is taken is refused
S1: state picture larger than the display: → "The picture can't be wider than the display (121 mm)."
S2: state picture outside the display: → "These numbers put the picture 3 mm past the right edge."
I1: entry: Measure my display on the Boards shelf, or in Cutout when it is set to Displays
I2: Enter or Next moves to the next measurement; Back returns
I3: exit: Save, which is there after the seventh measurement, adds the display to My library and to the open project; Cancel or Esc changes nothing
A1: each step's hint is announced with its field
