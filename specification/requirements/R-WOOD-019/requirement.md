---
id: R-WOOD-019
title: Printed plan set
status: active
version: pending
rev: 2
page: REQ.WOOD
slot: reqs
order: 19
source: [F-WOOD-7.C6, F-WOOD-7.C7, F-WOOD-7.AC4, F-WOOD-7.AC5, F-WOOD-7.AC6]
constrained_by: [A-DRW-1, A-UI-1, A-XCH-1, A-DOC-1, M-DRW-1]
design: [DLG-WOOD-03.E1, DLG-WOOD-03.E2, DLG-WOOD-03.E3, DLG-WOOD-03.E4, DLG-WOOD-03.E5, DLG-WOOD-03.S1, DLG-WOOD-03.S2, DLG-WOOD-03.I1, DLG-WOOD-03.I2, DLG-WOOD-03.I3, DLG-WOOD-03.A1]
requires: [R-WOOD-012, R-WOOD-014, R-WOOD-016, R-WOOD-018, R-DRW-005]
hash: 01c96cb89a3e
pins: [specification@0.21.3]
refs: [A-DOC-1, A-DRW-1, A-UI-1, A-XCH-1, R-WOOD-014]
---

C1: A-DRW-1 MUST make these sheets in this order: Overall with front, side and top views and the outer sizes; Exploded with numbered parts in build order; one per distinct cut part with its dimensions and its quantity in the cut list; Joinery details with one enlarged view per kind of joint, when there are joints; Cut list; and Sheet layout when there are sheet parts.
C2: A-DRW-1 MUST write dimensions as fractions to 1/32 in in inch documents.
C3: A-DRW-1 MUST support Letter and Tabloid, and continue a table on another page when it is longer than one.
C4: A-DRW-1 MUST offer a 1:1 template, tiled as in R-WOOD-014, for each part with a curved edge, and refer to it on the part's sheet.
C5: A-XCH-1 MUST write all chosen sheets into one PDF with "Sheet n of m" on each.
C6: A-DOC-1 MUST store the paper, the choice and the order of the sheets with the project when the plans are exported, as one step of Undo, and A-DRW-1 redraws them from the model each time.
C7: A-UI-1 MUST let the member leave out sheets and change their order, show how many pages the result has, and warn when Test fit has open reports without stopping the export.
C8: A-DRW-1 MUST make no page of its own for a part that cannot be computed, or that is not placed in Assembly while others are, and A-UI-1 names every such part in the window.
V1: The coffee table's chosen four sheets and a bookshelf's full set have the right content, count and scale.
