---
id: SCR-WOOD-08
title: Cut list, Lumber order and Sheet layout
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-7, F-WOOD-2 (E1), F-WOOD-3 (E2)]
satisfies: [F-WOOD-2.AC3, F-WOOD-3.AC3, F-WOOD-7.AC1, F-WOOD-7.AC2, F-WOOD-7.AC3, F-WOOD-7.AC6]
source: [SRC-23#p18, SRC-26#p17, SRC-20#p17]
hash: 26b8007d963e
pins: [definition@0.2.0]
---

E1: Cut list | parts with the cut process | grouped by stock; "Part", "Qty", "Thickness", "Width", "Length", "Grain", "Notes"
E2: Notes | joints | "+1 in tenon, 2 ends"
E3: Rough sizes | — | switch; shows each part with the extra for milling
E4: Lumber order | — | per stock: board feet, sheets or pieces; "Waste" with "FAS · 20 %" or "#1 common · 30 %", or a number
E5: Sheet layout | sheets | each sheet with labelled parts, grain lines, "81 % used"
E6: Kerf and Grain | saw profile | "1/8 in"; "Keep grain direction" on; each with a one-line explanation on hover
E7: Optimise | — | recomputes the layout
E8: Save CSV, Print | — | buttons
S1: state empty: no cut parts → "No parts to cut yet · Cut a part from stock"
S2: state does not fit: a part is larger than its sheet → listed above the layout in red with its size
S3: state no stock: a body is marked cut but has no stock → amber row "Pick a stock"
I1: entry: "Cut list" in the toolbar, then the tabs "Cut list", "Lumber order", "Sheet layout"
I2: click a row → selects the part in the view, and the reverse
I3: change a size in the model → the lists change at once
A1: the lists are tables with headers; the layout has a text list of parts per sheet
<!-- file: prose.md -->
Three views of the same parts: what to cut, what to buy, where to cut it.
