---
id: R-FEAT-034
title: Add a lip and groove to halves that are already split
status: active
version: pending
rev: 1
page: REQ.FEAT
slot: reqs
order: 34
requires: [R-FEAT-022]
source: [F-FEAT-12.AC5, F-FEAT-12.C5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1]
design: [SCR-MODEL-10.E9]
hash: 43598f68f552
pins: [specification@0.20.9]
refs: [A-EVAL-1, R-FEAT-022]
---

C1: A-EVAL-1 MUST add a lip to one picked body and a groove to another where their walls meet on a common plane, with the rules of R-FEAT-022.
C2: A-EVAL-1 MUST measure the wall along the seam and size the lip from the thinnest place.
C3: A-EVAL-1 MUST leave the lip out over openings that cross the seam.
C4: A-EVAL-1 MUST return an error when the bodies do not meet on one plane or no wall is closed along the seam.
C5: A-EVAL-1 MUST give the groove the clearance on both sides of the lip, as the walls of two bodies need not line up.
V1: The result is compared with the two-part enclosure.
