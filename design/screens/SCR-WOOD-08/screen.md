---
id: SCR-WOOD-08
title: Cut list, Lumber order and Sheet layout
status: active
version: pending
rev: 6
maturity: draft
area: WOOD
serves: [F-WOOD-7, F-WOOD-2 (E1), F-WOOD-3 (E2)]
satisfies: [F-WOOD-2.AC3, F-WOOD-3.AC3, F-WOOD-7.AC1, F-WOOD-7.AC2, F-WOOD-7.AC3, F-WOOD-7.AC6]
source: [SRC-23#p18, SRC-26#p17, SRC-20#p17]
hash: fb5f5881dd35
pins: [definition@0.12.4]
---

E1: Cut list | parts with the cut process | grouped by stock, the largest part first, with what to buy of the stock in the heading of its group; "Part", "Qty", "Thickness", "Width", "Length", "Grain", "Notes"
E2: Notes | joints | "+1 in tenon, 2 ends"; the length of the row has it already
E3: Rough sizes | — | switch, on the first tab only; shows each part of a rough board with the extra for milling
E4: Lumber order | — | per stock: board feet, sheets or pieces; "Waste" with "FAS · 20 %" or "#1 common · 30 %", or a number that the member types; it counts for all rough lumber of the project
E5: Sheet layout | sheets | one sheet at a time, with labelled parts, grain lines, its measures, the first three cuts dashed and numbered, "81 % used" in the line above it; arrows go to the sheet before and the next one
E6: Kerf and Grain | the widest saw the parts were cut with, else 1/8 in | "1/8" in the unit of the project; "Keep grain direction" on; each with a one-line explanation on hover
E7: Optimise | — | recomputes the layout; while it works it reads Cancel and stops it
E8: Save CSV, Print | — | buttons; Save CSV writes the cut list whichever tab is open, and Print takes the tab that is open; where the names of the tabs would lose their room, they stand in a row of their own below the tabs, with Rough sizes
S1: state empty: no cut parts → "No parts to cut yet · Cut a part from stock"
S2: state does not fit: a part is larger than its sheet → listed above the layout in red with its size
S3: state no stock: a body is marked cut but has no stock → amber row "Pick a stock" above these parts; a click on it selects them
S4: state out of date: a part, how often it is placed, the kerf or the grain setting changed after the layout was made → "Out of date: the parts or settings changed · Optimise" in amber above the old layout, which is drawn paler; it stays until Optimise or until the tab is opened again
S5: state working: → "Working out the layout…"; the other tabs and the view can be used meanwhile; stopped before the first layout is ready → "No layout yet · Click Optimise"
S6: state not in the list: parts with a stock that are made in another way, a part that cannot be computed, or a drawn part that is not placed in Assembly while others are → a line below the list, "Made another way, not listed: ‹names›", "Cannot be computed, not listed: ‹names›" or "Not placed in Assembly, not listed: ‹names›"; on the other two tabs "Not placed in Assembly, not counted: ‹names›"
S7: state no lumber: no part has a stock → "Nothing to buy yet · Give the parts a stock" in the order, and no part from a sheet → "No parts from sheets · Give a part a sheet stock" in the layout
I1: entry: "Cut list" in the toolbar, then the tabs "Cut list", "Lumber order", "Sheet layout"
I2: click a row → selects the part in the view, and the reverse
I3: change a size in the model → the lists change at once
I4: the panel stands below the view and stays while other tools are used; its cross or a second click on the tool closes it
I5: hover → a row says its sizes with decimals, a line of rough lumber its board feet before rounding
I6: change the waste, the kerf or the grain setting → one undoable step, kept in the project
I7: Save CSV → asks where; then "Saved as ‹file›" below the tabs, or the reason why not
A1: the lists are tables with headers; the layout has a text list of parts per sheet
