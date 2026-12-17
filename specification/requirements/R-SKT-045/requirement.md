---
id: R-SKT-045
title: One interface sketch shapes both sides of a join
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 45
source: [F-SKT-11.C4, F-SKT-11.AC5]
constrained_by: [A-ASM-1, A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-011]
design: [SCR-SKETCH-08]
hash: 94d05708eca9
pins: [specification@0.10.28]
---

C1: A-ASM-1 MUST own the interface sketch, on the plane where the joint's two parts meet, and delete it together with the joint.
C2: A-EVAL-1 MUST add the shape, extruded by the depth, to the one part, and cut the same shape from the other.
C3: A-EVAL-1 MUST enlarge the cut by the fit clearance on each side of the outline, and by the same clearance in depth.
C4: A-UI-1 MUST let the clearance be picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed as a value per side.
C5: A-EVAL-1 MUST rebuild both parts when the sketch, the depth or the fit changes.
C6: A-DOC-1 MUST swap the part that adds and the part that cuts on request.
C7: A-DOC-1 MUST show the result in each part's history as a step named after the joint, which can be suppressed there.
C8: A-UI-1 MUST show a red ghost with the reason, and not apply the shape, when a side cannot be built.
C9: A-UI-1 MUST keep OK disabled until the sketch holds at least one region.
V1: A dovetail is drawn once; both parts' volumes and the gap between them are measured, before and after a change.
