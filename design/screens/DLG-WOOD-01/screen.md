---
id: DLG-WOOD-01
title: Cabinet and Drawers
status: active
version: 0.17.3
rev: 3
maturity: draft
area: WOOD
serves: [F-WOOD-4]
satisfies: [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC5, F-WOOD-4.AC6]
source: [SRC-23#p6, SRC-23#p7, SRC-15#p23]
hash: 82087ee0a42e
pins: [definition@0.12.3]
---

E1: Outside size | — | "Width", "Depth", "Height"; any field takes a formula
E2: Joinery and Back | — | "Dado and rabbet"; "1/4 in, in a groove"; the line under them names the sheet, "Made from 3/4 in birch plywood"
E3: Panel list | a part of the cabinet is selected, as after OK | "Top", "Bottom", "Left side", "Right side", "Back", each with "Edit joint" and "Edit panel"; under them "Change size" and "Add drawers"; a selected part of a drawer adds its own row, and the second button edits the drawers once the cabinet has them
E4: Drawers: Count and Heights | — | a number from 1 to 12; "Even" or "Graduated" as pictures; the tip of "Graduated" says that the smallest is on top
E5: Drawers: Slides | the project's slides and the Hardware shelf | "Longest that fits: 24 in", then each length, such as "22 in, 1/2 in gap"
E6: Drawers: Boxes and Fronts | — | "1/2 in, rabbet joints"; "Overlay" or "Inset" as pictures
E7: Section picture | the opening, seen from above | always drawn, each gap labelled, such as "1/2 in slide gap" and "3/8 in overlay"; it shows the fronts under the pointer, or else the chosen ones
S1: state no sheet stock: → "Pick a sheet stock first" with a button to the shelf
S2: state too small: the inside would be 0 or less → the field is red and the reason above "OK" gives the smallest size that works, such as "No room inside: the width must be more than 1.42 in"
S3: state slides too long: → "22 in slides need 22 1/2 in inside; this cabinet has 20" and the next shorter slide is offered as a button, "Use 18 in slides"; like every refusal it stands above "OK", outside the part that scrolls
I1: entry: "Cabinet" in the toolbar; click a cabinet, or select it, ▸ "Drawers" in the toolbar, or "Add drawers" under E3
I2: hover a row of E3 → that panel is highlighted in the view
I3: Edit panel → opens the panel's sheet, front edge and finished size under the list; the cabinet keeps its other panels
I4: "Change size", or the button for the drawers once there are some → opens the tool of that step with its values; every panel and drawer follows, and a change made to one panel is kept
A1: pictures have names; the rows of the panel list are reached with Tab, and each button is spoken with the name of its panel
