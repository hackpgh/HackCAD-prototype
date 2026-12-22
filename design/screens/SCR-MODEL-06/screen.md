---
id: SCR-MODEL-06
title: Fillet and Chamfer
status: active
version: 0.12.3
rev: 2
area: MODEL
maturity: draft
serves: [F-FEAT-3]
satisfies: [F-FEAT-3.AC1, F-FEAT-3.AC2, F-FEAT-3.AC3, F-FEAT-3.AC4, F-FEAT-3.AC5, F-FEAT-3.AC6]
source: [SRC-18#p24, SRC-18#p33, SRC-22#p8, SRC-24#p6, SRC-25#p10]
hash: 8f472fd4192b
pins: [definition@0.11.2, design@0.16.15]
---

E1: Group row | letter badge in the group's colour, number of edges, value | "A · 8 edges ·" and the size field, "r_top = 12"; a click on the badge makes it the active group. Above the rows, Fillet and Chamfer switch the kind of the step.
E2: Add group | button | starts the next letter; edges picked next go to it.
E3: Same as | per group: "—" or another group | shows "= A" in place of the size field; a parameter is typed by its name in the size field.
E4: Tangent chain | switch, on by default | picks edges that meet smoothly together.
E5: Inside corners | button | picks every inside edge of the body into the active group.
E6: Corners | Standard or Smooth blend | Fillet only.
E7: Type | Equal distance, Two distances, Distance + angle | Chamfer only; the second and third add a field.
E8: Flip side | button | Chamfer only; swaps which face gets the first value.
E9: Edge badges | group letter beside the middle of each picked edge in the viewport, the edge drawn in the group's colour | drag a badge to move its edge to another group.
S1: empty: "Click the edges to round".
S2: too large: the picked edges and the ghost are red and the card reads "Too large for this edge: 5 mm on <edge>, which has room for 3 mm beside it. Try 1.5 mm."; Enter does nothing.
S3: cannot be built at any size: "This edge cannot be rounded · Use a chamfer instead".
S4: last edge of a group removed: the group disappears and the letters of the others stay.
I1: entry: F for Fillet, C for Chamfer (outside a sketch); double-click an edge to take its whole loop; Shift adds.
I2: clicking a picked edge again removes it from its group.
I3: switching between Fillet and Chamfer keeps the edges and groups.
A1: groups differ by letter as well as colour.
