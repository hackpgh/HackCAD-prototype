---
id: R-FEAT-021
title: Split a body with pins, dovetails or screw bosses
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 21
requires: [R-HIST-004, R-FEAT-009, R-FEAT-016]
source: [F-FEAT-7.AC1, F-FEAT-7.AC2, F-FEAT-7.AC3, F-FEAT-7.AC4, F-FEAT-7.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, A-PRM-1, A-LIB-1, A-UI-1, M-BODY-1]
design: [SCR-MODEL-10.E1, SCR-MODEL-10.E2, SCR-MODEL-10.E3, SCR-MODEL-10.E4, SCR-MODEL-10.E5, SCR-MODEL-10.S1, SCR-MODEL-10.S2, SCR-MODEL-10.I2, SCR-MODEL-10.A1]
hash: ba12c3532e03
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST split one or more bodies on a plane or flat face, with an offset, into two sets of bodies that together have the volume of the original.
C2: A-EVAL-1 MUST add the given number of alignment pins to one half and matching holes to the other, larger by the clearance on every side and at the tip.
C3: A-EVAL-1 MUST size pins by default at Ø4 × 5 mm with a 0.5 mm chamfer, spread as far apart as the cut face allows with at least 1.2 mm of material round each hole.
C4: A-EVAL-1 MUST add dovetails across the cut with sides of 15° and the clearance on each side.
C5: A-EVAL-1 MUST add screw bosses with a clearance hole and head seat in one half and a tapped hole or insert hole in the other, sized from the chosen screw.
C6: A-EVAL-1 MUST use printer.slip as the clearance by default.
C7: A-EVAL-1 MUST return an error when the plane misses every body, and name each pin or boss without enough material.
C8: A-UI-1 MUST let pins and bosses be dragged along the cut face and keep their positions relative to the cut's outline when it changes.
V1: The toaster is split and the parts are measured.
