**Requirement.** Cut from stock makes a part from two sizes: drag a rectangle on the sheet and type the length and width, or type only a length on a board, whose width is known. The thickness is the stock's. The part becomes a step in the history, its sizes can be formulas, and it remembers its stock, grain and finished size even after more cuts and joints. It is marked cut. A part that is larger than the sheet or board is refused, with the size that is too large; panels glued from boards are not limited in width. Without a stock, the tool asks for one first.

**Rationale.** The link to the stock is what the cut list, the joints and the CNC job use later (SRC-20#p5).

**Verification.** GoogleTest for the feature, Qt Test for the drag.
