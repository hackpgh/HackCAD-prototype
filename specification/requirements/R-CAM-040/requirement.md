---
id: R-CAM-040
title: One place from which a depth counts
status: active
version: pending
rev: 5
page: REQ.CAM
slot: reqs
order: 40
source: [F-CAM-2.C1]
constrained_by: [A-CAM-1]
design: [SCR-CAM-01.S8, SCR-CAM-02.E2, SCR-CAM-02.S1]
requires: [R-CAM-002, R-CAM-003, R-CAM-010, R-CAM-015]
hash: ff372a5368fe
refs: [A-CAM-1, A-UI-1]
---

C1: A-CAM-1 MUST count the depth of a cut that is shown, typed, listed or named in a message from the top of the blank as it lies on the machine in its setup.
C2: A-UI-1 MUST name this place in words beside the depth, with how much lower the part begins and how deep the cut is in the part when the two differ.
C3: A-CAM-1 MUST leave the operation and its path as they are when the depth that is shown is typed, in the units and the rounding of the display.
C4: A-CAM-1 MUST keep a typed depth in the project as the distance below the top of the part, so that a project made before and a blank that is changed keep how deep the cut goes into the part.
C5: A-CAM-1 MUST refuse a depth that cannot be cut, with a reason that counts from the top of the blank.
C6: A-CAM-1 MUST start every setup from the blank as all cuts together that are switched on and have a path in the setups before leave it, where the highest material that is left on a side is where the blank ends, and MUST use this blank for the depths, the paths, the heights above the blank, the check of the bit's length, the zero and the messages of the setup; within a setup the blank at its start stays the reference.
C7: A-UI-1 MUST say in a setup that starts from a thinner blank which operations have to be cut first, how much each, or several of them together, take off and how thick the blank is then.
C8: A-UI-1 MUST say when an earlier setup cuts away, or may cut away, the face or the point that the zero of a setup lies on, and when a facing takes off tabs of an earlier setup or a part of their height.
C9: A-CAM-1 MUST, when it cannot be told how thick the blank is in a setup, count on the thickness with which no cut gets deeper than planned, and A-UI-1 MUST say then why it is not certain, on which thickness the setup counts, how thin or thick the blank may be instead, and to measure it before cutting.
V1: No number that is typed as it is shown cuts deeper or less deep than before.
V2: No bit goes deeper into the part than planned, moves quickly through material or cuts lower under the blank than allowed, when the setups are cut in their order.
