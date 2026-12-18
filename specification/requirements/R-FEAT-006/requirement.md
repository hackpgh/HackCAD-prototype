---
id: R-FEAT-006
title: Sweep a profile along a path, also on a curved face
status: active
version: 0.12.4
rev: 1
page: REQ.FEAT
slot: reqs
order: 6
requires: [R-FEAT-002]
source: [F-FEAT-1.AC6, F-FEAT-1.AC8]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-13.E4, SCR-MODEL-13.E5, SCR-MODEL-13.E6, SCR-MODEL-13.E7, SCR-MODEL-13.S3]
hash: a90448254cf0
pins: [specification@0.10.28]
refs: [A-EVAL-1, R-FEAT-002]
---

C1: A-EVAL-1 MUST sweep a closed profile along a path of connected lines, arcs or splines of one sketch, open or closed.
C2: A-EVAL-1 MUST turn the profile with the path by default, and keep its direction in space when Keep upright is chosen.
C3: A-EVAL-1 MUST fill corners of the path that are not smooth with a mitre.
C4: A-EVAL-1 MUST, with Follow face, lay the path onto the picked flat face and the flat or round faces that join it smoothly, and keep the profile's centre on the surface and its axis along the surface normal.
C5: A-EVAL-1 MUST sweep a round profile from a diameter alone, without a profile sketch.
C6: A-EVAL-1 MUST return an error with the place when the path bends more tightly than the profile allows, or leaves the face with Follow face.
C7: A-EVAL-1 MUST support the four operations with the rules of R-FEAT-002.
V1: The volume of a swept tube and the distance of the toaster's bead from its surface are measured.
