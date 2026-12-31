---
id: R-CAM-040
title: One place from which a depth counts
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 40
source: [F-CAM-2.C1]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E2, SCR-CAM-02.S1]
requires: [R-CAM-002, R-CAM-003, R-CAM-010]
hash: b7d18e1f55b3
refs: [A-CAM-1, A-UI-1]
---

C1: A-CAM-1 MUST count the depth of a cut that is shown, typed, listed or named in a message from the top of the blank as it lies on the machine in its setup.
C2: A-UI-1 MUST name this place in words beside the depth, with how much lower the part begins and how deep the cut is in the part when the two differ.
C3: A-CAM-1 MUST leave the operation and its path as they are when the depth that is shown is typed, in the units and the rounding of the display.
C4: A-CAM-1 MUST keep a typed depth in the project as the distance below the top of the part, so that a project made before and a blank that is changed keep how deep the cut goes into the part.
C5: A-CAM-1 MUST refuse a depth that cannot be cut, with a reason that counts from the top of the blank.
V1: No number that is typed as it is shown cuts deeper or less deep than before.
