---
id: R-WOOD-018
title: Sheet layout
status: active
version: pending
rev: 2
page: REQ.WOOD
slot: reqs
order: 18
source: [F-WOOD-7.C5, F-WOOD-7.AC3]
constrained_by: [A-WOOD-1, A-UI-1, A-DRW-1, M-STOCK-1]
design: [SCR-WOOD-08.E5, SCR-WOOD-08.E6, SCR-WOOD-08.E7, SCR-WOOD-08.S2]
requires: [R-WOOD-016, R-WOOD-004, R-DRW-001]
hash: ed74c5b3fefb
pins: [specification@0.21.3]
refs: [A-DRW-1, A-UI-1, A-WOOD-1]
---

C1: A-WOOD-1 MUST place every sheet part, in its quantity in the cut list, on as few sheets of its stock as it finds, with at least the saw's kerf between parts and no part over the edge.
C2: A-WOOD-1 MUST keep each part's grain along the sheet's grain while Keep grain direction is on, and otherwise, or for stock without grain, also turn parts by 90°.
C3: A-WOOD-1 MUST arrange parts so that every sheet can be cut with straight cuts from edge to edge of the remaining piece, and number the first three cuts.
C4: A-WOOD-1 MUST use rectangles around parts that are not rectangular.
C5: A-WOOD-1 MUST report the share of each sheet's area that its parts use, rounded to whole percent.
C6: A-WOOD-1 MUST list a part that does not fit the empty sheet, with its size, and lay out the others.
C7: A-WOOD-1 MUST return the same layout for the same input, within 5 s for 60 parts, and be cancellable.
C8: A-DRW-1 MUST print each sheet on its own page with every part's name, size and grain.
C9: A-UI-1 MUST mark the layout as out of date when a part, its name, how often it is placed, the kerf or Keep grain direction changes, and compute it again on Optimise or when it is opened.
C10: A-WOOD-1 MUST take the widest kerf of the saws whose settings the parts carry, or 1/8 in, until the member sets a kerf from 0 to 1 in.
C11: A-UI-1 MUST name beside the layout the drawn parts that are not placed in Assembly while others are, and that the layout therefore leaves out.
V1: Parts that just fit with the kerf use one sheet and those that just do not use more; grain, cuts and repeatability hold.
