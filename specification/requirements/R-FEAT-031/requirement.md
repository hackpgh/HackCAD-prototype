---
id: R-FEAT-031
title: Join two bodies with a living hinge
status: active
version: 0.20.18
rev: 2
page: REQ.FEAT
slot: reqs
order: 31
requires: [R-FEAT-009]
source: [F-FEAT-12.AC4, F-FEAT-12.C2, F-FEAT-12.C6]
constrained_by: [A-EVAL-1, A-KERN-1, A-PROF-1, A-UI-1]
design: [SCR-MODEL-15.E2, SCR-MODEL-15.S1, SCR-MODEL-15.S2]
hash: 5bb3037e720a
pins: [specification@0.20.9]
refs: [A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST join two bodies that lie side by side by a strip of the given thickness over the gap between them, along the whole shared edge or a given width.
C2: A-EVAL-1 MUST round the strip into both bodies with a radius equal to its thickness.
C3: A-EVAL-1 MUST refuse a thickness below the printer's smallest wall (the nozzle width), and name that value.
C4: A-EVAL-1 MUST refuse a gap that is too small to fold to 180°, less than 3.2 × thickness, and name the smallest gap.
C5: A-EVAL-1 MUST return one body, and lay the strip on the side of the print bed when the bodies share a bottom plane.
C6: A-UI-1 MUST show a strip thinner than the nozzle, or a gap too small to fold, as a red ghost with the reason of C3 or C4 and MUST NOT add the hinge.
V1: A box with a lid is joined, and the strip is measured.
