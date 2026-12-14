---
id: DLG-WOOD-01
title: Cabinet and Drawers
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-4]
satisfies: [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC5]
source: [SRC-23#p6, SRC-23#p7, SRC-15#p23]
hash: 23b6de127713
pins: [definition@0.2.0]
---

E1: Outside size | — | "Width", "Depth", "Height"; any field takes a formula
E2: Joinery and Back | — | "Dado and rabbet"; "1/4 in, in a groove"
E3: Panel list | after OK | "Top", "Bottom", "Left side", "Right side", "Back", each with "Edit joint" and "Edit panel"
E4: Drawers: Count and Heights | — | a number; "Even" or "Graduated (smallest on top)" as pictures
E5: Drawers: Slides | Hardware shelf | "Side mount, 22 in, 1/2 in gap"
E6: Drawers: Boxes and Fronts | — | "1/2 in plywood, rabbet joints"; "Overlay 3/8 in" or "Inset" as pictures
E7: Section picture | the opening | drawn in section with each gap labelled, while a choice is hovered
S1: state no sheet stock: → "Pick a sheet stock first" with a button to the shelf
S2: state too small: the inside would be 0 or less → red field with the smallest possible size
S3: state slides too long: → "22 in slides need 22 1/2 in inside; this cabinet has 20" and the next shorter slide is offered
I1: entry: "Cabinet" in the toolbar; click a front opening ▸ "Drawers"
I2: hover a row of E3 → that panel is highlighted in the view
I3: Edit panel → opens that panel's sizes; the cabinet keeps its other panels
A1: pictures have names; the panel list is a normal list
<!-- file: prose.md -->
Three numbers in, five panels out, and a list that shows what was made (UF-02).
