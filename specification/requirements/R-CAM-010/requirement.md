---
id: R-CAM-010
title: Pocket toolpaths
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 10
source: [F-CAM-2.C2, F-CAM-2.AC6]
constrained_by: [A-CAM-1, ADR-5]
design: [SCR-CAM-02.E8, SCR-CAM-02.S3]
requires: [R-CAM-009]
hash: 19a302236c71
pins: [specification@0.21.4]
refs: [A-CAM-1, R-CAM-007]
---

C1: A-CAM-1 MUST keep the tool inside the pocket's boundary, with no more than 0.02 mm of cut outside it.
C2: A-CAM-1 MUST clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
C3: A-CAM-1 MUST cut in layers no deeper than the depth per pass, which is the published one of the tool for the material or the one that the member typed (R-CAM-007), and which can never exceed the tool's cutting length; without either it MUST ask for one and make no path.
C4: A-CAM-1 MUST enter each layer by a ramp or a helix of at most 3 degrees.
C5: A-CAM-1 MUST only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
C6: A-CAM-1 MUST leave islands standing and end on the pocket's exact depth and wall, within 0.02 mm.
C7: A-CAM-1 MUST report material that the tool cannot reach, with the place and the narrowest width.
C8: A-CAM-1 MUST report "no safe path" when the tool does not fit at all.
V1: A measured pocket has the right depth and walls, and the bit's path never leaves it.
