---
id: R-DRW-005
title: Import model dimensions
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 5
source: [F-DRW-2.C3, F-DRW-2.AC2, F-DRW-2.AC3]
constrained_by: [A-DRW-1, M-DRW-1]
design: [SCR-DRAW-01.E4, SCR-DRAW-01.I4, SCR-DRAW-01.I6]
requires: [R-DRW-004]
hash: 932f168bcae5
pins: [specification@0.21.1]
---

C1: A-DRW-1 MUST place every driving sketch and feature dimension of the drawn part exactly once, in a view where its geometry is seen at true length.
C2: A-DRW-1 MUST prefer, among such views, the one where the geometry is visible and not hidden, then a section, then the view with the fewest dimensions.
C3: A-DRW-1 MUST place dimensions so that no two labels overlap, no label covers a visible edge, and linear ones stack outside the outline 10 mm from it and 8 mm apart on paper.
C4: A-DRW-1 MUST join equal holes and equal radii into one dimension with a count, such as 4X Ø6.
C5: A-DRW-1 MUST place dimensions of faces marked as machined before all others when space is short.
C6: A-DRW-1 MUST list dimensions it could not place, and leave reference dimensions out.
C7: A-DRW-1 MUST add only dimensions not yet on the sheet when run again, and make the import one undoable step.
V1: Counts, views and overlaps are right for the router table top, and a second import adds nothing.
