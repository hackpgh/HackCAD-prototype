---
id: R-DRW-009
title: Hole and thread callouts
status: active
version: 0.21.0
rev: 2
page: REQ.DRW
slot: reqs
order: 9
source: [SRC-45, F-DRW-3.C3, F-DRW-3.AC2, F-DRW-3.AC3]
constrained_by: [A-DRW-1, M-DRW-1]
design: [SCR-DRAW-01.E4]
requires: [R-DRW-004]
hash: 2e24893882b9
refs: [A-DRW-1]
pins: [specification@0.21.1]
---

C1: A-DRW-1 MUST write the callout of a hole from its hole feature: count, diameter or thread, depth, then the second line for a counterbore or countersink.
C2: A-DRW-1 MUST use the symbols ⌀ diameter, ↧ depth, ⌴ counterbore and ⌵ countersink, and embed the fonts they are drawn with in an exported PDF. Where the sheet's font lacks a symbol, it comes from another font of the computer.
C3: A-DRW-1 MUST name metric threads as M5×0.8, and inch threads as 1/4-20 UNC or 1/4-28 UNF, followed by the thread's depth.
C4: A-DRW-1 MUST draw the thread itself in the simplified way: a thin circle of three quarters at the major diameter from above, and thin lines along the thread from the side.
C5: A-DRW-1 MUST join equal holes of one pattern or one feature into a single callout with a count, 4X.
C6: A-DRW-1 MUST write the callout of a slotted hole as its width, its whole length and SLOT, then its depth or THRU, joined with a count when equal, and place it when model dimensions are imported.
V1: The text and drawing of each hole type match the expected callout, and change with the hole.
