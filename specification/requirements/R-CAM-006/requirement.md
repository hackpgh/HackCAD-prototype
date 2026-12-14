---
id: R-CAM-006
title: Recommended bit with a reason
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 6
source: [F-CAM-3.AC1, F-CAM-3.AC2, F-CAM-3.C3]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E3, SCR-CAM-02.E4]
requires: [R-CAM-005]
hash: 1b9068bdf2cc
---

C1: A-CAM-1 MUST only recommend a tool whose type suits the operation, whose diameter is no larger than the narrowest place it must enter, and whose reach is at least the depth of the cut.
C2: A-CAM-1 MUST prefer tools owned by the space, and among those that qualify MUST take the largest diameter, then the tool already used in the job, then the lowest drawer name.
C3: A-CAM-1 MUST recommend an upcut tool for a pocket and a compression or downcut tool for an outline in sheet goods, if one qualifies.
C4: A-CAM-1 MUST recommend a 60 degree V-bit for engraved lines up to 0.6 mm wide if the space owns one.
C5: A-CAM-1 MUST give each recommendation a reason of one sentence that names the limit that decided it.
C6: A-CAM-1 MUST report "no suitable bit", with the size and type needed, when nothing qualifies.
C7: A-CAM-1 MUST NOT recommend an unsuitable tool instead.
V1: The T-track pocket gets the 1/4 in flat upcut from drawer B3, and the fence scale gets the 60 degree V-bit.
