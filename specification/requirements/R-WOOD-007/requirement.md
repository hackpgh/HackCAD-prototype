---
id: R-WOOD-007
title: Point out parts that a joint made longer
status: active
version: pending
rev: 3
page: REQ.WOOD
slot: reqs
order: 7
source: [F-WOOD-3.C3, F-WOOD-3.AC3]
constrained_by: [A-EVAL-1, A-UI-1, A-WOOD-1]
design: [SCR-WOOD-03.E5, SCR-WOOD-03.A1, SCR-WOOD-08.E2]
requires: [R-WOOD-006]
hash: c1af159f2b48
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-UI-1, A-WOOD-1]
---

C1: A-EVAL-1 MUST report with each joint the parts whose length changed, the amount at each end, and whether it is a tenon or goes into a groove.
C2: A-UI-1 MUST highlight those parts after the joint is made, and say "8 joints · 4 parts got longer", until the next action.
C3: A-WOOD-1 MUST write a note on the part's row in the cut list: "+1 in tenon" for one end, "+1 in tenon, 2 ends" for two equal ones, the same with "dado", "rabbet" or "box joint", and unlike additions after one another, as in "+1/4 in dado, +1/2 in tenon".
C4: A-WOOD-1 MUST give in the row the full length to cut, with the tenons included.
V1: The report, the highlight and the note agree with the parts' lengths.
