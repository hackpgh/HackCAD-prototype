---
id: R-FEAT-026
title: Run a profile around picked edges
status: active
version: 0.19.15
rev: 1
page: REQ.FEAT
slot: reqs
order: 26
requires: [R-FEAT-006, R-FEAT-010, R-FEAT-023]
source: [F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3, F-FEAT-9.AC4]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-12.E1, SCR-MODEL-12.E2, SCR-MODEL-12.E3, SCR-MODEL-12.E4, SCR-MODEL-12.E5, SCR-MODEL-12.E6, SCR-MODEL-12.S2, SCR-MODEL-12.S3]
hash: ea9092ce0b8e
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1]
---

C1: A-EVAL-1 MUST sweep a closed sketch profile along one or more chains of picked edges as Cut, Join or New body.
C2: A-EVAL-1 MUST place the profile's origin on the edge, with the sketch's own X axis into the face the edge bounds and its Y axis along the other face, whatever plane the sketch lies on, and turn it over with Upside down and Other side.
C3: A-EVAL-1 MUST mitre sharp corners, and turn the profile round the corner's axis where the edges are joined by an arc.
C4: A-EVAL-1 MUST offset the whole profile by the gap of the chosen fit, outwards for a cut and inwards for a join or a new body, and move it along its X axis by the inset.
C5: A-DOC-1 MUST store a reference to the profile's sketch, so that all steps that use it follow one change.
C6: A-EVAL-1 MUST return an error for an open profile and for a corner that is too tight for the profile, and name the corner.
C7: A-EVAL-1 MUST read the picked edges of another body as that body is at the step, so that later steps on it do not move the profile.
V1: The Gridfinity cell, foot and lip are made from one profile and put together.
