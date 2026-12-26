**Requirement.** Cut from stock makes a part from two sizes: drag a rectangle on the sheet and type the length and width, or type only a length on a board, whose width is known. The thickness is the stock's. The part becomes a step in the history, its sizes can be formulas, and it remembers its stock, grain and finished size even after more cuts and joints. It is marked cut. A part that is larger than the sheet or board is refused, with the size that is too large; panels glued from boards are not limited in width. Without a stock, the tool asks for one first. The step can be opened again in the history to change it.

**Rationale.** The link to the stock is what the cut list, the joints and the CNC job use later (SRC-20#p5).

**As built (#75).** The step is `stock_cut` (M-FEAT-1): `length` and `width` accept formulas, the corner and the angle are plain numbers. The thickness is not kept on it, so a stock that is measured again changes the part. The view `stock_cuts` gives the finished size, from the bounding box along the part's own directions. Panels glued from boards come with R-WOOD-010; until then every part is limited to the width of its stock. A part whose grain would run past the sheet is refused, not turned without a word.

**Verification.** GoogleTest for the feature, Qt Test for the drag. The tenon of TC-4 is an extrude until joints exist.
