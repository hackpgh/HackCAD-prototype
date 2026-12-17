---
id: R-FEAT-012
title: Blend corners smoothly
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 12
requires: [R-FEAT-010]
source: [F-FEAT-3.AC3, F-FEAT-3.AC6]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-06.E6, SCR-MODEL-06.S2, SCR-MODEL-06.S3]
hash: cc699eddf9fe
pins: [specification@0.10.15]
---

C1: A-KERN-1 MUST, with Smooth blend, fill each corner where three or more rounds meet with one face that joins every neighbouring round within 0.5° and 0.001 mm.
C2: A-KERN-1 MUST make the standard corner when Smooth blend is off.
C3: A-KERN-1 MUST return which edge or corner fails, the radius asked for, and the size of the neighbouring face that limits it.
C4: A-EVAL-1 MUST report a smooth blend that cannot be built as its own error, so that the standard corner can be offered as a fix.
V1: The toaster's top is rounded, and the angle between neighbouring faces is measured along the corner patches.
