---
id: R-CAM-013
title: Hole operations from the hole's type
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 13
source: [F-CAM-2.AC3, F-CAM-2.AC4, F-CAM-2.C3]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E1, SCR-CAM-02.E2, SCR-CAM-06.I2]
requires: [R-CAM-009]
hash: 1a00dc78dce8
pins: [specification@0.21.4]
refs: [A-CAM-1]
---

C1: A-CAM-1 MUST create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit or with a tolerance narrower than 0.1 mm, drill undersize and helical bore.
C2: A-CAM-1 MUST group holes of the same type and size into one operation per step.
C3: A-CAM-1 MUST withdraw the drill to 2 mm above the stock after every peck of at most three diameters when the hole is deeper than three diameters.
C4: A-CAM-1 MUST aim a fitted bore at the middle of its limits and finish with a spring pass of 0.1 mm.
C5: A-CAM-1 MUST tap at a feed equal to the pitch x spindle speed.
C6: A-CAM-1 MUST refuse to tap on a machine whose profile does not declare tapping support.
C7: A-CAM-1 MUST refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it; until then the operation has no path.
C8: A-CAM-1 MUST state the difference in size.
C9: A-CAM-1 MUST cut a hole with a flat bit along a helix when no drill of its size is owned and the flat bit is smaller than the hole.
C10: A-CAM-1 MUST end a hole that goes through 0.5 mm below the blank unless the member types another amount, MUST say how far the bit goes below the work, and MUST NOT take a bit deeper than its cutting length, measured from the top of the blank.
C11: A-CAM-1 MUST refuse to tap when no operation before it opens the hole, when the pitch of the tap is not the pitch of the thread, or when nobody published or typed a spindle speed for it.
V1: The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.
