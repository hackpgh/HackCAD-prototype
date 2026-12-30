---
id: R-WOOD-002
title: Use a stock in a project
status: active
version: 0.21.3
rev: 2
page: REQ.WOOD
slot: reqs
order: 2
source: [F-WOOD-1.C3, F-WOOD-1.C4, F-WOOD-1.C5, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC4, F-WOOD-1.AC5, F-WOOD-1.AC6]
constrained_by: [A-DOC-1, A-PRM-1, A-EVAL-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-01.E2, SCR-WOOD-01.E3, SCR-WOOD-01.E4, SCR-WOOD-01.E5, SCR-WOOD-01.E6, SCR-WOOD-01.S1, SCR-WOOD-01.S4, SCR-WOOD-01.I1, SCR-WOOD-01.I2, SCR-WOOD-01.I4, SCR-WOOD-01.I5]
requires: [R-WOOD-001]
hash: d80b29b086fc
pins: [specification@0.21.4]
refs: [A-DOC-1, A-EVAL-1, A-PRM-1, A-UI-1]
---

C1: A-DOC-1 MUST keep a copy of every stock used in the document, with its rough and milled sizes, so the project opens without the library.
C2: A-PRM-1 MUST expose stock.thickness, stock.width and stock.name of the project stock as read-only parameters of scope Material; inside a part they refer to that part's stock.
C3: A-PRM-1 MUST use the milled thickness when a stock has one, and the actual thickness otherwise.
C4: A-DOC-1 MUST store, for a rough board, a milled thickness, or one milled side for a square, as a number or an expression, and refuse a value larger than the rough thickness.
C5: A-EVAL-1 MUST rebuild every part and joint that uses a stock when its thickness changes.
C6: A-UI-1 MUST set the stock of the selected parts, or of the parts drawn next when nothing is selected, on "Use this stock" and on a double-click.
C7: A-UI-1 MUST place a sheet or board at the origin, not counted as a part, when a card is dragged into the view or used in an empty model.
C8: A-DOC-1 MUST give a new part the stock chosen for the parts drawn next, or that of the project when there is none.
C9: A-DOC-1 MUST let the actual sizes of a stock be changed for this project alone, keeping those of the library to return to.
C10: A-UI-1 MUST let the sheet or board at the origin be taken away; one lies there at a time.
V1: stock.thickness has the true or milled thickness, parts follow it, and cards do what they say.
