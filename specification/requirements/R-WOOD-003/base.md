---
id: R-WOOD-003
title: Cut a part from stock
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 3
source: [F-WOOD-2.C1, F-WOOD-2.AC1, F-WOOD-2.AC3, F-WOOD-2.AC4]
constrained_by: [A-EVAL-1, A-DOC-1, A-UI-1, M-STOCK-1, M-PART-1]
design: [SCR-WOOD-02.E1, SCR-WOOD-02.E4, SCR-WOOD-02.S1, SCR-WOOD-02.S2, SCR-WOOD-02.I1, SCR-WOOD-02.I2, SCR-WOOD-02.I3]
requires: [R-WOOD-002, R-FAB-001]
hash: abfa73735465
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST make from a stock, a length and a width a body as thick as the stock, as a history feature whose sizes accept expressions.
C2: A-EVAL-1 MUST take the width from the board when the stock is a board and no width is given.
C3: A-DOC-1 MUST store on the part its stock, its grain direction and its finished size, and set its process to cut.
C4: A-EVAL-1 MUST refuse a part longer or wider than the largest piece of the stock in the way its grain runs, naming the size that is exceeded; a stock that is glued up is not limited in width.
C5: A-DOC-1 MUST keep the link to the stock when later features cut the part, and take the finished size from the part's bounding box after all its features, joints included.
C6: A-UI-1 MUST draw the rectangle from the drag, accept typed sizes with Tab between them, and commit the part as one undoable step.
C7: A-UI-1 MUST ask for a stock and open the shelf when none has been chosen.
V1: Parts have the stock's thickness and the typed sizes, remember their stock, and are refused when too large.
<!-- file: TC-1.md -->
---
id: TC-1
title: The router table top
verifies: [C1, C3, C6]
---

Qt Test.

**Given** a new project with 3/4 in MDF as stock,
**when** the test clicks Cut from stock, drags from the sheet's corner, types 20, Tab, 14, names it Table top and presses Enter,
**then** the body is 20 × 14 × 0.75 in, is marked cut, has MDF as stock, and one Undo removes it.
<!-- file: TC-2.md -->
---
id: TC-2
title: A length of board
verifies: [C2]
---

GoogleTest.

**Given** a 2×4,
**when** 36 is given as length and no width,
**then** the body is 36 × 3.5 × 1.5 in.
<!-- file: TC-3.md -->
---
id: TC-3
title: Too large
verifies: [C4, C7]
---

GoogleTest for the size, Qt Test for the missing stock.

**Given** a 48 × 96 sheet with grain along 96, and a project without stock,
**when** parts of 97 × 20, 50 × 60 with the grain along the 60, and 40 × 90 with the grain along the 90 are asked for, and the tool is started in the project without stock,
**then** the first two are refused, naming 96 and 48, the third is made, and the hint bar reads "Pick a stock first".
<!-- file: TC-4.md -->
---
id: TC-4
title: Later cuts keep the link
verifies: [C5]
---

GoogleTest.

**Given** the table top,
**when** a 3/8 in deep pocket and a tenon 1 in long at one end are added,
**then** the stock is still MDF and the finished size is 21 × 14 × 0.75 in.
<!-- file: prose.md -->
**Requirement.** Cut from stock makes a part from two sizes: drag a rectangle on the sheet and type the length and width, or type only a length on a board, whose width is known. The thickness is the stock's. The part becomes a step in the history, its sizes can be formulas, and it remembers its stock, grain and finished size even after more cuts and joints. It is marked cut. A part that is larger than the sheet or board is refused, with the size that is too large; panels glued from boards are not limited in width. Without a stock, the tool asks for one first.

**Rationale.** The link to the stock is what the cut list, the joints and the CNC job use later (SRC-20#p5).

**Verification.** GoogleTest for the feature, Qt Test for the drag.
