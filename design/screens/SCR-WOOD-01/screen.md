---
id: SCR-WOOD-01
title: Lumber and sheet shelves, and the Stock list
status: active
version: 0.17.3
rev: 3
maturity: draft
area: WOOD
serves: [F-WOOD-1]
satisfies: [F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC4, F-WOOD-1.AC5, F-WOOD-1.AC6]
source: [SRC-16#p20, SRC-20#p4, SRC-23#p5, SRC-26#p4]
hash: 8a88288a22b7
pins: [definition@0.12.3]
refs: [SCR-PARAM-01]
---

E1: Stock cards | shelves "Lumber" and "Sheet goods" of the library, and its search | name, true size underneath ("Plywood, 3/4 in (birch)" over "actual 0.71 in · 48 × 96"), picture in the colour of the wood
E2: Use this stock | on every card and in the panel | makes it the stock of the selected parts, or of the parts drawn next; in an empty project the board also lies at the origin
E3: Set as project stock | card menu and panel | new wood bodies start with it; off for the stock that is it already
E4: Mill to | panel of rough lumber | "Leave it rough", "Thickness" with "3/4", or "Square" with a size or parameter
E5: Stock list | card "Stock" in the upper left corner of the view | the project's stocks: rough and milled size, number of parts, the marks "✓ project stock", "parts drawn next" and "at the origin"; a click on a row opens its panel, the heading folds the list, "Take the board away" removes the one at the origin
E6: Edit sizes | panel | fields "Actual thickness", "Width" and "Length", "Keep in" with "This project only", "My library" and "Everyone in the space", "Save sizes" (or Enter in a field), and "Reset to library", which reads "Remove" for a stock that was added by hand
E7: New stock | panel, under the sizes | a name and "Add as new stock": like the stock shown, with the sizes in the fields, in the library that "Keep in" names, else in "My library"
E8: About the stock | top of the panel | true size, what it is sold as, whether it has grain, where the sizes come from (with a link to the standard) and what to know before relying on them
S1: state empty list: → "No stock yet · Pick a board or sheet and click Use this stock"
S2: state edited: an actual size differs from the library → "edited · library says 23/32 in" under the fields
S3: state error: a size is 0 or milled size is larger than rough → red field or line, "A board can't be milled thicker than it is"
S4: state not used: the project does not use the rough board shown → Mill to is off, "Use this stock first: the milled size belongs to the project"
I1: double-click a card, or Enter on it → same as E2
I2: drag a card into the view → places a sheet or board at the origin, for the parts drawn next
I3: hover an actual size → the line "Sold as 3/4 in, really 23/32 in"
I4: Esc, or selecting something in the model → the panel of the stock closes
I5: click a card, a row of E5 or "From" in SCR-PARAM-01.E6 → opens the panel of that stock
A1: cards are announced with name and actual size
