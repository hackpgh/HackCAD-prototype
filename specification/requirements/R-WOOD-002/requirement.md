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
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST keep a copy of every stock used in the document, with its rough and milled sizes, so the project opens without the library.
C2: A-PRM-1 MUST expose stock.thickness, stock.width and stock.name of the project stock as read-only parameters of scope Material; inside a part they refer to that part's stock.
C3: A-PRM-1 MUST use the milled thickness when a stock has one, and the actual thickness otherwise.
C4: A-DOC-1 MUST store, for a rough board, a milled thickness, or one milled side for a square, as a number or an expression, and refuse a value larger than the rough thickness.
C5: A-EVAL-1 MUST rebuild every part and joint that uses a stock when its thickness changes.
C6: A-UI-1 MUST set the stock of the selected parts, or of the parts drawn next when nothing is selected, on "Use this stock" and on a double-click.
C7: A-UI-1 MUST place a sheet or board at the origin, not counted as a part, when a card is dragged into the view or used in an empty model.
V1: stock.thickness has the true or milled thickness, parts follow it, and cards do what they say.
