---
id: R-MOT-012
title: Suggest lengths and Make links
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 12
source: [F-MOT-3.AC3, F-MOT-3.AC4, F-MOT-3.C2, F-MOT-3.C3]
constrained_by: [A-MOT-1, A-KERN-1, A-PROF-1]
design: [DLG-MOTION-03.E3, DLG-MOTION-04.E1, DLG-MOTION-04.E2, DLG-MOTION-04.E3, DLG-MOTION-04.E4, DLG-MOTION-04.S1]
requires: [R-MOT-011]
hash: b346c06c74c8
pins: [specification@0.20.9]
---

C1: A-MOT-1 MUST propose, for a wanted swing from 5 to 120 degrees, a rocker length to 0.5 mm with the crank, coupler and ground kept, whose swing is within 1 degree of the wish and whose crank turns fully.
C2: A-MOT-1 MUST say so when no such rocker exists, and then propose a crank length by the same rule, or the nearest swing that is possible.
C3: A-MOT-1 MUST NOT change a length until the member accepts the proposal.
C4: A-MOT-1 MUST change the parameter on acceptance where the length comes from one.
C5: A-MOT-1 MUST make one body for each moving bar, with round ends, the given thickness and width, and pin holes at the pivots sized by the pin and the chosen fit.
C6: A-MOT-1 MUST, with Stack in layers on, place the bars on separate layers so that they do not touch in any position of the cycle.
C7: A-MOT-1 MUST refuse a width less than the pin hole plus 2.4 mm, giving the least width.
C8: A-MOT-1 MUST keep the bars linked to the sketch, and give them the print process.
V1: A wish of 51 degrees proposes a 15 mm rocker, and the toaster's bars are three separate bodies.
