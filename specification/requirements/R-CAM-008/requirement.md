---
id: R-CAM-008
title: Missing bit, its consequence and renumbering
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 8
source: [F-CAM-3.AC3, F-CAM-3.AC5, F-CAM-3.C5, F-CAM-3.C6]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E6, SCR-CAM-02.S2, SCR-CAM-02.I3, SCR-CAM-02.A2, SCR-CAM-06.E4]
requires: [R-CAM-006]
hash: 1b84a57b8f98
refs: [A-CAM-1]
---

C1: A-CAM-1 MUST mark an operation "needs a bit" when no suitable bit is owned.
C2: A-CAM-1 MUST keep that state until the member accepts a substitute or adds a bit.
C3: A-CAM-1 MUST offer as substitutes only tools that can make the cut without removing material outside the shape allowed by the hole or pocket.
C4: A-CAM-1 MUST mark the one with the smallest effect as the safe choice.
C5: A-CAM-1 MUST state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud when the diameter of the screw hole is given, and 0.03 in is said when it is not.
C6: A-CAM-1 MUST NOT change a tool without the member's action.
C7: A-CAM-1 MUST renumber the job's tools on request, in the order of first use from T1 without gaps.
C8: A-CAM-1 MUST update every operation, the setup sheet and the files that are posted afterwards.
C9: A-CAM-1 MUST mark the simulation out of date after a substitution, and the posted files out of date after renumbering.
V1: The countersink operation warns, the 90 degree V-bit clears the warning, and renumbering closes the gap.
