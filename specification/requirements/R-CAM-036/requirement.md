---
id: R-CAM-036
title: "Board sequence: drilling, flip and outline"
status: active
version: pending
rev: 6
page: REQ.CAM
slot: reqs
order: 36
source: [F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.C3, F-CAM-8.C4]
constrained_by: [A-CAM-1]
design: [DLG-CAM-07.E1, DLG-CAM-07.E3, DLG-CAM-07.E4, SCR-CAM-05.E2]
requires: [R-CAM-035, R-CAM-017, R-CAM-011]
hash: fc92f62af8b1
refs: [A-CAM-1]
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST order a single-sided board as isolation, one drilling operation per hole size from the smallest up, and the outline with tabs.
C2: A-CAM-1 MUST order a double-sided board as pin holes and top isolation in setup A, and bottom isolation, drilling and the outline in setup B, flipped on X by default.
C3: A-CAM-1 MUST turn the bottom copper over to match the flip, so that the pads of both sides are concentric with their holes within 0.05 mm.
C4: A-CAM-1 MUST drill with an owned drill within 0.05 mm of the hole's size, or mark the operation "needs a bit" and name the nearest one.
C5: A-CAM-1 MUST cut the outline with a bit of at most 2 mm by default, with four tabs of 2 x 0.5 mm.
C6: A-CAM-1 MUST keep the outline cut 0.2 mm or more away from copper, reporting where that is not possible.
C7: A-CAM-1 MUST drill 0.5 mm into the spoilboard and no deeper.
C8: A-CAM-1 MUST turn a board with copper on the bottom alone over for its one setup, and order it like a single-sided board.
C9: A-CAM-1 MUST name a hole that cuts more than 0.02 mm into copper that is not its own pad, with its place, and treat it as a finding that blocks posting.
C10: A-CAM-1 MUST name every hole that has no copper on either side, with its place, and MUST NOT block the job for it.
C11: A-CAM-1 MUST say for a board with copper on both sides and holes that the holes are not plated, so that the sides have to be joined by hand.
C12: A-CAM-1 MUST cut an opening inside the board after the holes and before the outline, with tabs of the same size as those of the outline.
C13: A-CAM-1 MUST lower the number of tabs that nobody typed to what finds room, and name with its place a piece that is left without tabs.
C14: A-CAM-1 MUST name every hole, opening and outline that does not go through the board, before the files are written.
C15: A-CAM-1 MUST hold back holes, openings and the outline of a board with copper when it cannot be worked out where the copper lies.
C16: A-CAM-1 MUST name a hole that is drawn as a ring with a line wider than 0.05 mm, with its place and its size inside the line, at the middle of it and outside, MUST say which of the three was taken, and MUST NOT make a job while such a line is wider than 0.1 mm and the member has not chosen one.
C17: A-CAM-1 MUST keep what the member chose about the lines of a layer with the board, and use it for the next file of that layer with the same name until the member chooses otherwise.
V1: A board with 12 holes of 0.9 mm and 30 of 1.0 mm gives a job of four operations.
