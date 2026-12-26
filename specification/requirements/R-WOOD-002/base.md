---
id: R-WOOD-002
title: Use a stock in a project
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 2
source: [F-WOOD-1.C3, F-WOOD-1.C4, F-WOOD-1.C5, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC4, F-WOOD-1.AC5]
constrained_by: [A-DOC-1, A-PRM-1, A-EVAL-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-01.E2, SCR-WOOD-01.E3, SCR-WOOD-01.E4, SCR-WOOD-01.E5, SCR-WOOD-01.S1, SCR-WOOD-01.I1, SCR-WOOD-01.I2]
requires: [R-WOOD-001]
hash: 52d2cc059249
pins: [specification@0.21.1]
---

C1: A-DOC-1 MUST keep a copy of every stock used in the document, with its rough and milled sizes, so the project opens without the library.
C2: A-PRM-1 MUST expose stock.thickness, stock.width and stock.name of the project stock as read-only parameters of scope Material; inside a part they refer to that part's stock.
C3: A-PRM-1 MUST use the milled thickness when a stock has one, and the actual thickness otherwise.
C4: A-DOC-1 MUST store, for a rough board, a milled thickness, or one milled side for a square, as a number or an expression, and refuse a value larger than the rough thickness.
C5: A-EVAL-1 MUST rebuild every part and joint that uses a stock when its thickness changes.
C6: A-UI-1 MUST set the stock of the selected parts, or of the parts drawn next when nothing is selected, on "Use this stock" and on a double-click.
C7: A-UI-1 MUST place a sheet or board at the origin, not counted as a part, when a card is dragged into the view or used in an empty model.
V1: stock.thickness has the true or milled thickness, parts follow it, and cards do what they say.
<!-- file: TC-1.md -->
---
id: TC-1
title: Thickness by name
verifies: [C2, C3]
---

GoogleTest.

**Given** a project with birch plywood 3/4 in as project stock, and a part using walnut 4/4 milled to 3/4,
**when** `stock.thickness` is evaluated in the project and inside the part,
**then** it is 0.71 and 0.75 in, and assigning to it is refused.
<!-- file: TC-2.md -->
---
id: TC-2
title: Milled squares
verifies: [C4]
---

GoogleTest.

**Given** maple 12/4 milled to `leg_sq` square with leg_sq = 2 1/4,
**when** leg_sq becomes 2 1/2, then 3 1/4,
**then** the milled side is 2.5 in, then refused with "A board can't be milled thicker than it is" and 2.5 in is kept.
<!-- file: TC-3.md -->
---
id: TC-3
title: Parts follow
verifies: [C1, C5]
---

GoogleTest.

**Given** a shelf in a dado made from plywood at 23/32 in, saved,
**when** it is opened with an empty library and the stock's thickness set to 0.70,
**then** the shelf is 0.70 in thick, the dado 0.70 in wide, and no reference is missing.
<!-- file: TC-4.md -->
---
id: TC-4
title: Three ways from a card
verifies: [C6, C7]
---

Qt Test.

**Given** an empty Woodworking project,
**when** the test clicks Use this stock on 3/4 in MDF, cuts a part, selects it and double-clicks 3/4 in plywood,
**then** a 48 × 96 in sheet lay at the origin, the Stock list first showed MDF, the part's stock is now plywood, and the parts count is 1.
<!-- file: prose.md -->
**Requirement.** Using a stock adds it to the project's own list, with a copy of its sizes, so the project opens on any computer. One stock can be the project's stock. Its thickness is then available everywhere as `stock.thickness` (and `stock.width`, `stock.name`): the milled thickness if one was given, else the actual one. Inside a part, the names mean that part's stock. Rough boards take a milled thickness, such as 3/4 for walnut 4/4, or a square, such as `leg_sq` for maple 12/4; more than the rough thickness is refused. If a thickness changes, parts and joints follow. "Use this stock", or a double-click on the card, sets the stock of the selected parts or of the next ones drawn. In an empty model it also places a sheet to cut from; that sheet is not a part.

**Rationale.** Dadoes fit the first time only when they use the real thickness (SRC-23#p5).

**Verification.** GoogleTest for values, Qt Test for the cards.
