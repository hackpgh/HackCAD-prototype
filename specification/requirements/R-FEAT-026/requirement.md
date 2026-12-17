---
id: R-FEAT-026
title: Run a profile around picked edges
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 26
requires: [R-FEAT-006, R-FEAT-010, R-FEAT-023]
source: [F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3, F-FEAT-9.AC4]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-12.E1, SCR-MODEL-12.E2, SCR-MODEL-12.E3, SCR-MODEL-12.E4, SCR-MODEL-12.E5, SCR-MODEL-12.E6, SCR-MODEL-12.S2, SCR-MODEL-12.S3]
hash: 32f5f722c76d
pins: [specification@0.10.15]
---

C1: A-EVAL-1 MUST sweep a closed sketch profile along one or more chains of picked edges as Cut, Join or New body.
C2: A-EVAL-1 MUST place the profile's origin on the edge, with its X axis in the face the edge bounds and its Y axis along the other face, and turn it over with Upside down and Other side.
C3: A-EVAL-1 MUST mitre sharp corners, and turn the profile round the corner's axis where the edges are joined by an arc.
C4: A-EVAL-1 MUST offset the whole profile by the gap of the chosen fit and by the inset.
C5: A-DOC-1 MUST store a reference to the profile's sketch, so that all steps that use it follow one change.
C6: A-EVAL-1 MUST return an error for an open profile and for a corner that is too tight for the profile, and name the corner.
V1: The Gridfinity cell, foot and lip are made from one profile and put together.
