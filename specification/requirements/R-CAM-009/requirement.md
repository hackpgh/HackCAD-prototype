---
id: R-CAM-009
title: Operations made from the model's features
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 9
source: [F-CAM-2.AC1, F-CAM-2.C1]
constrained_by: [A-CAM-1, A-EVAL-1, A-NAME-1]
design: [SCR-CAM-01.E3, SCR-CAM-01.E7, SCR-CAM-02.E2, SCR-CAM-01.I4, SCR-CAM-01.S4]
requires: [R-CAM-001, R-CAM-006]
hash: 4c9adbc7abbe
pins: [specification@0.10.15]
---

C1: A-CAM-1 MUST create one operation for each machining feature that can be reached from the setup's side, taking the shape, the depth and the side from the feature.
C2: A-CAM-1 MUST order new operations as pin holes, facing, pockets, holes, countersinks, engraving and the outline, with the outline always last in the job.
C3: A-CAM-1 MUST refuse a manual order that puts the outline before another operation of the same side, or anything before the pin holes.
C4: A-CAM-1 MUST list the features that can only be reached from the other side.
C5: A-CAM-1 MUST NOT create an operation that cuts through the part to reach them.
C6: A-CAM-1 MUST follow a changed feature.
C7: A-CAM-1 MUST mark an operation as a problem, keeping its settings, when its feature has been deleted.
C8: A-CAM-1 MUST limit the depth to the stock's thickness.
C9: A-CAM-1 MUST end a through cut 0.5 mm below the stock.
C10: A-REND-1 MUST draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength.
V1: The router table top gives five operations for setup A without any entry by the member.
