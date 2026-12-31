---
id: R-CAM-015
title: Facing
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 15
source: [F-CAM-2.C2]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E1]
requires: [R-CAM-009]
hash: 81550b8d0c0f
pins: [specification@0.21.4]
refs: [A-CAM-1]
---

C1: A-CAM-1 MUST cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall is in the way.
C2: A-CAM-1 MUST remove exactly the allowance, in the number of passes or the depth per pass that the member chose, MUST NOT take a bit deeper than its cutting length and MUST warn when a pass is deeper than the bit is known to take.
C3: A-CAM-1 MUST keep the tool out of neighbouring walls and report the strip that it could not face; the tool stays 0.5 mm off a wall.
C4: A-CAM-1 MUST approach the first cut from outside the stock, and MUST make no path when the tool cannot get to all of the face from there.
V1: The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
