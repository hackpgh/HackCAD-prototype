---
id: R-PRT-006
title: Orientation candidates side by side
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 6
source: [F-PRT-3.C1, F-PRT-3.C2, F-PRT-3.AC1, F-PRT-3.AC5]
constrained_by: [A-PRT-1, A-KERN-1, A-UI-1, A-DOC-1]
design: [SCR-PRINT-02.E1, SCR-PRINT-02.E2, SCR-PRINT-02.E3, SCR-PRINT-02.E5, SCR-PRINT-02.S2, SCR-PRINT-02.S3, SCR-PRINT-02.I3]
requires: [R-PRT-001, R-PRT-007]
hash: 04313303de34
pins: [specification@0.10.15]
---

C1: A-PRT-1 MUST propose up to six orientations of a body, taken from the planar faces of its convex hull on which it rests stably (its centre of mass projects inside the face), largest contact area first, leaving out orientations that do not fit the printer and repeats of a symmetric one.
C2: A-PRT-1 MUST give each candidate its contact area, its height, its support area as found by R-PRT-007, and its finish.
C3: A-PRT-1 MUST rate the finish by the share of surface area that slopes between 1° and 30° from horizontal: below 5 % "smooth", 5 % to 20 % "fair", above 20 % "rough".
C4: A-PRT-1 MUST recommend the candidate with the smallest support area, then the better finish, then the larger contact area, then the lower height, and give the deciding reason as one sentence.
C5: A-PRT-1 MUST offer the three most stable resting positions, marked "No flat side", when no stable planar face exists.
C6: A-DOC-1 MUST store the member's chosen orientation on the body and keep it through later edits and packing.
C7: A-PRT-1 MUST return the candidates of a body with up to 100,000 triangles within 2 s, and stop when a newer request arrives.
C8: A-UI-1 MUST show the candidates side by side, and let the member add one by clicking a flat face.
V1: Known solids get the expected recommendation, numbers and reason, and the choice persists.
