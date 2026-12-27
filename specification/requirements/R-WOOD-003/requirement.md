---
id: R-WOOD-003
title: Cut a part from stock
status: active
version: pending
rev: 2
page: REQ.WOOD
slot: reqs
order: 3
source: [F-WOOD-2.C1, F-WOOD-2.AC1, F-WOOD-2.AC3, F-WOOD-2.AC4]
constrained_by: [A-EVAL-1, A-DOC-1, A-UI-1, M-STOCK-1, M-PART-1]
design: [SCR-WOOD-02.E1, SCR-WOOD-02.E4, SCR-WOOD-02.S1, SCR-WOOD-02.S2, SCR-WOOD-02.I1, SCR-WOOD-02.I2, SCR-WOOD-02.I3]
requires: [R-WOOD-002, R-FAB-001]
hash: d554a0cddb7a
pins: [specification@0.20.9]
refs: [A-DOC-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST make from a stock, a length and a width a body as thick as the stock, as a history feature whose sizes accept expressions.
C2: A-EVAL-1 MUST take the width from the board when the stock is a board and no width is given.
C3: A-DOC-1 MUST make the part, its stock, its process cut and its first step in one command, keep the grain direction and the saw's values on that step, and work the finished size out when it is read.
C4: A-EVAL-1 MUST refuse a part longer or wider than the largest piece of the stock in the way its grain runs, naming the size that is exceeded; a part of a stock without grain may lie either way until a direction is picked, and a stock that is glued up is not limited in width.
C5: A-DOC-1 MUST keep the link to the stock when later features cut the part, and take the finished size from the part's bounding box after all its features, joints included.
C6: A-UI-1 MUST draw the rectangle from the drag, or from the corner of the sheet when sizes are typed without one, accept typed sizes with Tab between them, and commit the part as one undoable step.
C7: A-UI-1 MUST ask for a stock and open the shelf when none has been chosen.
C8: A-UI-1 MUST open the step again with its sizes and grain to change, and keep the saw that the part was cut with.
V1: Parts have the stock's thickness and the typed sizes, remember their stock, and are refused when too large.
