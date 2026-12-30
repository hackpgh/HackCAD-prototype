---
id: R-WOOD-009
title: Drawers for an opening
status: active
version: 0.21.3
rev: 2
page: REQ.WOOD
slot: reqs
order: 9
source: [F-WOOD-4.C3, F-WOOD-4.C4, F-WOOD-4.AC3, F-WOOD-4.AC5, F-WOOD-4.AC6]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1, M-FEAT-1]
design: [DLG-WOOD-01.E4, DLG-WOOD-01.E5, DLG-WOOD-01.E6, DLG-WOOD-01.E7, DLG-WOOD-01.S3]
requires: [R-WOOD-008]
hash: f9c9de1c37b3
pins: [specification@0.21.4]
refs: [A-EVAL-1, A-LIB-1, A-UI-1]
---

C1: A-EVAL-1 MUST make each drawer box as wide as the opening less the slides' gap on both sides, and as long as the slides.
C2: A-LIB-1 MUST give every drawer slide its length, gap per side and travel, and ship a side-mount slide in the lengths 8 to 28 in in steps of 2 in with a gap of 1/2 in.
C3: A-EVAL-1 MUST divide the height among 1 to 12 drawers, equally for Even, and for Graduated in the proportion n, n + 1, n + 2 and on from the top, where n is the number of drawers.
C4: A-EVAL-1 MUST make overlay fronts reach 3/8 in over the opening on every outer side and inset fronts stay 1/8 in inside it, with 1/8 in between fronts in both cases.
C5: A-EVAL-1 MUST make each box from 1/2 in plywood with rabbet joints by default, with a 1/4 in bottom in a groove, and 1 in lower than its front.
C6: A-EVAL-1 MUST add the fronts and boxes as cut parts and one pair of slides per drawer as bought parts, and follow the cabinet's size.
C7: A-EVAL-1 MUST refuse slides that need more than the inside depth less 1/2 in, and name the longest shorter slide in the library.
C8: A-UI-1 MUST show each choice of heights and fronts as a picture, and the opening in section with its gaps named, for the choice under the pointer or else the chosen one.
V1: The mill stand's three drawers have the expected widths and heights and follow the cabinet.
