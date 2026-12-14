---
id: SCR-MODEL-06
title: Fillet and Chamfer
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-3]
satisfies: [F-FEAT-3.AC1, F-FEAT-3.AC2, F-FEAT-3.AC3, F-FEAT-3.AC4, F-FEAT-3.AC5, F-FEAT-3.AC6]
source: [SRC-18#p24, SRC-18#p33, SRC-22#p8, SRC-24#p6, SRC-25#p10]
hash: 2369e2ce3002
pins: [definition@0.2.0]
---

E1: Group row | letter, colour, number of edges, value | "A · 8 edges · r_top = 12"; click to make it the active group.
E2: Add group | button | starts the next letter; edges picked next go to it.
E3: Same as | per group: another group or a parameter | shows "= A" and locks the value.
E4: Tangent chain | switch, on by default | picks edges that meet smoothly together.
E5: Inside corners | button | picks every inside edge of the body into the active group.
E6: Corners | Standard or Smooth blend | Fillet only.
E7: Type | Equal distance, Two distances, Distance + angle | Chamfer only; the second and third add a field.
E8: Flip side | button | Chamfer only; swaps which face gets the first value.
E9: Edge badges | group letter on each picked edge in the viewport | drag a badge to move its edge to another group.
S1: empty: "Click the edges to round".
S2: too large: the edges concerned are red and the card reads "Too large for this edge · Try 1.5 mm".
S3: cannot be built at any size: "This edge cannot be rounded · Use a chamfer instead".
S4: last edge of a group removed: the group disappears and the letters of the others stay.
I1: entry: F for Fillet, C for Chamfer (outside a sketch); double-click an edge to take its whole loop; Shift adds.
I2: clicking a picked edge again removes it from its group.
I3: switching between Fillet and Chamfer keeps the edges and groups.
A1: groups differ by letter as well as colour.
<!-- file: prose.md -->
One panel for rounds and bevels. Edges are gathered in lettered groups, and each group has one value.
