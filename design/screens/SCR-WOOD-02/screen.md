---
id: SCR-WOOD-02
title: Cut from stock
status: active
version: pending
rev: 2
maturity: draft
area: WOOD
serves: [F-WOOD-2]
satisfies: [F-WOOD-2.AC1, F-WOOD-2.AC2, F-WOOD-2.AC4, F-WOOD-2.AC5]
source: [SRC-16#p20, SRC-20#p5]
hash: 0d4df4441924
pins: [definition@0.12.1]
---

E1: Size fields | — | "Length" and "Width" beside the rectangle, or "Length" only on a board; Tab moves between them
E2: Grain arrow | the part being drawn | on the rectangle, with wood-grain lines
E3: Grain choice | — | "along the 20 in side" and "along the 14 in side"; the numbers follow the rectangle
E4: Name | — | "Part 1" until typed over
E5: Saw cut | saw profile | "1/8 in · from Table saw", with the line "The saw turns this much wood into dust at each cut"
S1: state no stock: → the tool asks in the hint bar, "Pick a stock first", and opens the shelf
S2: state too big: the rectangle leaves the stock → red outline and "Longer than the sheet (96 in)"
S4: state made: the finished part is selected → its arrow stays on it, and Properties names its stock, its finished size and its grain
S3: state no grain: the stock is MDF or another material without grain → E3 reads "MDF has no grain" and still allows a direction
I1: entry: "Cut from stock" in the toolbar, or in search
I2: drag on the sheet from a corner → the rectangle; on a board, drag along it; sizes typed without a drag → the rectangle starts at the sheet's corner
I3: Enter or OK → the part is made, with a cut chip; Esc → nothing is made
I4: the step is opened again in the history → the same panel with its sizes and grain, on the saw it was cut with
A1: E3 is a pair of radio buttons with the side lengths in their names
