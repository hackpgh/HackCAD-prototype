---
id: SCR-WOOD-07
title: Inlay
status: active
version: 0.17.5
rev: 4
maturity: draft
area: WOOD
serves: [F-WOOD-6]
satisfies: [F-WOOD-6.AC1, F-WOOD-6.AC2, F-WOOD-6.AC3]
source: [SRC-15#p27, SRC-26#p15]
hash: 65ec9238965d
pins: [definition@0.12.4]
refs: [SCR-MODEL-14]
---

E1: Pocket depth | — | "1/8 in"
E2: Insert stock | the stocks of the project and of the library that are at least as thick as the pocket | a list, such as "Maple 1/8 in"
E3: Fit | — | "Tight (glue-in) · 0.002 in", "Standard · 0.005 in", "Loose · 0.010 in": the word with the number per side, in the unit of the project; the middle one is chosen at first
E4: Minimum inside radius | the shape and the bits | a value such as "1/16 in", half of the bit; it is read only, and hover shows the bit and the corner it makes
E5: Preview | — | the pocket in the face and the insert above it, with rings around the corners that become round; none while a finished step is changed
E6: Shape | where the shape comes from | "Shape of a sketch" or "Drawing file"; a drawing file has the fields of SCR-MODEL-14.E3 and E9, and the position and angle of SCR-MODEL-14.E5 as numbers
E7: Picked | the shape or the face that was clicked | its name; before a click the hint below the view asks for it
E8: Per side | the gap, for a number of one's own | a value; empty means the number of the fit
E9: Smallest bit | 1/4, 1/8 or 1/16 in | "As large as the shape lets it", or one of the bits
S1: state open shape: → "The shape is not closed" with the gap marked
S2: state too fine: a part of the shape is narrower than the smallest bit → the edges it leaves are amber, "A 1/8 in bit can't reach here."; OK stays on
S3: state no stock: none is as thick as the pocket is deep → the button "Add a stock…" below E2 opens the shelf Sheet goods
I1: entry: the tool "Inlay" in the woodworking toolbar, then a click on a closed shape of a sketch, or an SVG or DXF file dropped on a flat face
I2: OK → makes both parts in one step; editing the step opens the same panel
A1: fit choices read their number, such as "Standard, 0.005 in smaller per side"
