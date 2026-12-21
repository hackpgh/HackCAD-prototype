---
id: R-WOOD-005
title: Dado, rabbet and box joints
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 5
source: [F-WOOD-3.C1, F-WOOD-3.C2, F-WOOD-3.AC1, F-WOOD-3.AC4, F-WOOD-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1]
design: [SCR-WOOD-03.E1, SCR-WOOD-03.E2, SCR-WOOD-03.E3, SCR-WOOD-03.S1, SCR-WOOD-03.S2, SCR-WOOD-03.I2, SCR-WOOD-03.I3, SCR-WOOD-03.I4, SCR-WOOD-03.I1]
requires: [R-WOOD-003]
hash: b915f81deb99
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST evaluate a joint as one history feature that changes both parts, and remove it from both when it is undone, suppressed or deleted.
C2: A-EVAL-1 MUST cut for a dado a groove in the first part as wide as the second part's real thickness plus the fit gap, 1/4 in deep by default, and lengthen the second part by that depth into the groove.
C3: A-EVAL-1 MUST cut for a rabbet a step along the end of the first part, as wide as the second part's real thickness plus the fit gap and half the first part's thickness deep by default, and lengthen the second part to fill it.
C4: A-EVAL-1 MUST cut for a box joint matching fingers along the shared corner of two parts, filling the width with the largest odd number of equal fingers that are not narrower than the thinner part's thickness; the member can set another odd number.
C5: A-EVAL-1 MUST use a fit gap of 0 in by default and accept 0 to 1/16 in, shared equally by both sides of the groove or finger.
C6: A-EVAL-1 MUST take sizes from the parts' real thickness, and recompute the joint when a part's thickness, position or size changes.
C7: A-EVAL-1 MUST refuse a joint of parts that do not meet within 1/64 in, or a depth that leaves less than 1/16 in of wood, and give the reason.
V1: Each joint changes both parts by the stated sizes, the parts touch without overlapping, and the joint follows a change of stock.
