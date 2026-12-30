---
id: R-CAM-039
title: Touching nets block posting
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 39
source: [F-CAM-8.C6]
constrained_by: [A-CAM-3, A-CAM-1, A-ELEC-1]
design: [SCR-CAM-05.E5]
requires: [R-CAM-038, R-CAM-023]
hash: 2e4880964309
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST ask A-ELEC-1 for the board's copper conflicts whenever a job made from a board is posted.
C2: A-CAM-3 MUST refuse to post any setup of the job while a conflict exists, naming the two nets and the place of each one.
C3: A-CAM-3 MUST refuse to post when the conflicts cannot be worked out.
C4: A-CAM-3 MUST NOT take that as "no conflict".
C5: A-UI-1 MUST open the board at the conflict when its reason is clicked.
V1: The night light with SDA over 5V cannot be posted until the overlap is fixed.
