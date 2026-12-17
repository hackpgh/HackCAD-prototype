---
id: R-FEAT-018
title: Repeat steps or bodies in a line, a circle or along a path
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 18
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC1, F-FEAT-6.AC2, F-FEAT-6.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-PRM-1, M-FEAT-1]
design: [SCR-MODEL-11.E1, SCR-MODEL-11.E2, SCR-MODEL-11.E3, SCR-MODEL-11.E4, SCR-MODEL-11.E5, SCR-MODEL-11.E6, SCR-MODEL-11.E7, SCR-MODEL-11.S1, SCR-MODEL-11.S2, SCR-MODEL-11.S3, SCR-MODEL-11.S4, SCR-MODEL-11.I2]
hash: 994b0263a7df
pins: [specification@0.10.15]
---

C1: A-EVAL-1 MUST repeat the picked steps or bodies linearly in one or two directions, around an axis, or along a path, where the count includes the original.
C2: A-EVAL-1 MUST accept whole counts from 0 to 1,000 per direction and at most 10,000 copies in all, and return an error for other values.
C3: A-EVAL-1 MUST give a valid empty result for count 0, which removes the original from the result as well, and only the original for count 1.
C4: A-EVAL-1 MUST compute the gap (length − count × item size) ÷ (count + 1) with Fit evenly, and place the items with that gap between them and at both ends.
C5: A-EVAL-1 MUST spread a full circle by 360° ÷ count, and a part circle so that the first and last copy lie at its ends.
C6: A-EVAL-1 MUST unite copies of bodies that touch into one body with Merge, and keep bodies that do not touch separate with a notice.
C7: A-EVAL-1 MUST skip the copies that the member has switched off, and keep the positions of the others.
C8: A-EVAL-1 MUST build the other copies of a step when some do not touch the body, and report how many do not.
V1: The baseplate and the divider of the bin are built with changing counts.
