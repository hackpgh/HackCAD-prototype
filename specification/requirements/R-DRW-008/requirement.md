---
id: R-DRW-008
title: Hole table
status: active
version: pending
rev: 3
page: REQ.DRW
slot: reqs
order: 8
source: [F-DRW-3.C1, F-DRW-3.C2, F-DRW-3.AC1, F-DRW-3.AC2, F-DRW-3.AC4]
constrained_by: [A-DRW-1, M-DRW-1]
design: [SCR-DRAW-01.E6, SCR-DRAW-01.I7]
requires: [R-DRW-003]
hash: e429c61e3b73
pins: [specification@0.20.18]
refs: [A-DRW-1]
---

C1: A-DRW-1 MUST list every hole whose axis is perpendicular to the chosen view and that opens towards the viewer, one row per hole, with the columns Hole, X, Y, Size and Depth, whether a hole step or a cut-out circle made it. A slotted hole has a row with its width and length, 5.5 × 20 SLOT.
C2: A-DRW-1 MUST tag holes with a letter for each distinct size and type and a number within it (A1, A2, B1; no letters I, O and Q), ordered by size from small to large, then from left to right and bottom to top.
C3: A-DRW-1 MUST measure X and Y from the lower left corner of the part's outline in that view, or from a corner or the middle of a round edge that the member picks, and mark that point as 0,0 on the view. When what was picked is gone, it MUST measure from where that was last and say so.
C4: A-DRW-1 MUST write "THRU" as the depth of a through hole and the depth of the full diameter for a blind one, of the thread for a tapped one.
C5: A-DRW-1 MUST place each tag beside its hole without covering another tag or a visible edge, with a line to the hole when it stands farther off. Where the sheet has no such place, a tag MAY cover an edge but no other text.
C6: A-DRW-1 MUST update rows, tags and positions after a rebuild and keep the tags of holes that did not change size or type. A tag that was given MUST NOT be given to another hole.
C7: A-DRW-1 MUST give "No holes face this view" and place nothing when there are none.
C8: A-DRW-1 MUST give a view at most one table, refuse one for a section, a detail or an isometric view, and take the table away with its view.
V1: The table of a known plate has the right rows, tags and coordinates before and after edits.
