---
id: R-FEAT-002
title: Extrude regions with direction, start, taper and operation
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 2
requires: [R-FEAT-001, R-HIST-004]
source: [F-FEAT-1.AC1, F-FEAT-1.AC3, F-FEAT-1.AC4, F-FEAT-1.AC8]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-PRM-1, M-FEAT-1, M-BODY-1]
design: [SCR-MODEL-05.E1, SCR-MODEL-05.E2, SCR-MODEL-05.E3, SCR-MODEL-05.E4, SCR-MODEL-05.E5, SCR-MODEL-05.E6, SCR-MODEL-05.S1, SCR-MODEL-05.S6]
hash: b7163f3a1020
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST extrude one or more closed regions of a sketch, or flat faces, in one step.
C2: A-EVAL-1 MUST support the directions One side, Symmetric (the distance is the total) and Two distances, and the end To face, which follows that face.
C3: A-EVAL-1 MUST start the extrude on the sketch plane or at an offset from it, positive in the extrude direction.
C4: A-EVAL-1 MUST taper the sides by −45° to +45°, where a positive angle makes the section smaller with distance.
C5: A-EVAL-1 MUST support New body, Join, Cut and Intersect on all bodies of the part that the shape touches, or on those the member picks.
C6: A-EVAL-1 MUST return an error when a Join, Cut or Intersect touches no body, when the taper closes the section before the end, and when To face does not meet the shape.
C7: A-EVAL-1 MUST remove zero-thickness remains and merge faces that lie in one surface after Join.
C8: A-UI-1 MUST let every number of the panel be a number with unit, an expression or =name.
V1: The tutorial extrudes are rebuilt and measured.
