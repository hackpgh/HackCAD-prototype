---
id: R-MOT-010
title: Test full travel and Press buttons
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 10
source: [F-MOT-2.AC1, F-MOT-2.AC5, F-MOT-2.C4, F-MOT-2.C7]
constrained_by: [A-MOT-1]
design: [SCR-MOTION-01.E1]
requires: [R-MOT-009]
hash: 95268acdd395
refs: [A-MOT-1]
---

C1: A-MOT-1 MUST run each free joint with limits from its lowest to its highest limit and back, one after another with the others at rest, and then all together.
C2: A-MOT-1 MUST run a revolute joint without limits through one full turn.
C3: A-MOT-1 MUST leave out a slider without limits and say so.
C4: A-MOT-1 MUST run joints tied by a link once, through their driver.
C5: A-MOT-1 MUST bring every joint back to where it was when the study ends or is stopped.
C6: A-MOT-1 MUST check each button cap that lies over a switch by moving it by the switch's travel, and report "reaches the switch", "does not reach" with the missing distance, or "binds" with the part that it hits.
C7: A-MOT-1 MUST say "not checked" of a switch whose travel nobody stated, that is a shape without a button, or that has no cap within 10 mm over its button.
V1: The slide runs from 0 to 500 and the pan from -45° to 45°, and then both together.
