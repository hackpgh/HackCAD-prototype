---
id: SCR-WOOD-01
title: Lumber and sheet shelves, and the Stock list
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-1]
satisfies: [F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC4, F-WOOD-1.AC5]
source: [SRC-16#p20, SRC-20#p4, SRC-23#p5, SRC-26#p4]
hash: e093ae949139
pins: [definition@0.2.0]
---

E1: Stock cards | shelves "Lumber" and "Sheet goods" | name, true size underneath ("Plywood, 3/4 in (birch)" over "actual 0.71 in · 48 × 96"), picture
E2: Use this stock | on every card | makes it the stock of the selected part, or of the parts drawn next
E3: Set as project stock | card menu and panel | new wood bodies start with it
E4: Mill to | panel of rough lumber | "Thickness" with "3/4", or "Square" with a size or parameter
E5: Stock list | the project's stocks | rough and milled size, number of parts, "project stock" mark
E6: Edit sizes | panel | fields for actual thickness, width and length, with "Reset to library"
S1: state empty list: → "No stock yet · Pick a board or sheet and click Use this stock"
S2: state edited: an actual size differs from the library → "edited · library says 23/32 in" beside it
S3: state error: a size is 0 or milled size is larger than rough → red field, "A board can't be milled thicker than it is"
I1: double-click a card → same as E2
I2: drag a card into the view → places a sheet or board at the origin
I3: hover an actual size → the line "Sold as 3/4 in, really 23/32 in"
A1: cards are announced with name and actual size
<!-- file: prose.md -->
Nominal names for finding, true sizes for modelling, always side by side.
