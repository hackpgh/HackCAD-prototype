---
id: R-FEAT-029
title: Engrave scales and the router-table fence scale
status: active
version: pending
rev: 1
page: REQ.FEAT
slot: reqs
order: 29
requires: [R-FEAT-028]
source: [F-FEAT-11.AC4, F-FEAT-11.C3, F-FEAT-11.C4]
constrained_by: [A-EVAL-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-14.E6, SCR-MODEL-14.E7, SCR-MODEL-14.E8, SCR-MODEL-14.E10]
hash: e2c0d6dd11d1
pins: [specification@0.21.3]
refs: [A-EVAL-1]
---

C1: A-EVAL-1 MUST make a scale from a zero point, a direction, a length, a tick spacing and a number spacing, with a tick at zero and at every spacing up to and including the length.
C2: A-EVAL-1 MUST place each tick from the zero point directly, so that errors do not add up, within 0.001 mm.
C3: A-EVAL-1 MUST make ticks at whole numbers longer than half ones and those longer than the rest, and place the numbers beside the long ticks.
C4: A-EVAL-1 MUST make the fence scale as two rules from front to back, one at each end of the fence, 7 1/2 in long, with a tick every 1/4 in, a number every inch and 0.02 in deep.
C5: A-EVAL-1 MUST put the fence scale's zero at the centre of the clicked bit opening and its numbers upright for a reader at the front, and follow the opening when it moves.
C6: A-EVAL-1 MUST add a left-right rule only when it is switched on.
C7: A-EVAL-1 MUST put the two rules of the fence scale as far apart as the face allows, 24 in at most, and accept another distance.
V1: The ticks of the router table are measured from the bit.
