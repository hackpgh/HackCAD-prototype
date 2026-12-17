---
id: R-MOT-011
title: Linkage sketch with a live check
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 11
source: [F-MOT-3.AC1, F-MOT-3.AC2, F-MOT-3.C1]
constrained_by: [A-MOT-1, A-SOLV-1]
design: [DLG-MOTION-03.E1, DLG-MOTION-03.E2, DLG-MOTION-03.E4, DLG-MOTION-03.S1, DLG-MOTION-03.S2, DLG-MOTION-03.S3, DLG-MOTION-03.A1]
requires: [R-MOT-008]
hash: cba75ab84ddd
pins: [specification@0.10.15]
---

C1: A-MOT-1 MUST make a linkage from two picked pivots with crank, coupler, rocker and ground lengths, each a dimension that accepts parameters, with ground following the pivots.
C2: A-MOT-1 MUST name the type by comparing the shortest plus the longest length with the other two: crank-rocker, double crank, double rocker (one link turns fully between them) or triple rocker, and change point when they are equal within 0.01 mm.
C3: A-MOT-1 MUST say whether the crank turns fully, and the rocker's swing to a whole degree, or the crank's range when it does not turn fully.
C4: A-MOT-1 MUST say that the bars cannot meet when the longest is longer than the other three together.
C5: A-MOT-1 MUST refuse a length that is not greater than zero.
C6: A-UI-1 MUST update the line within 100 ms of each key press.
C7: A-UI-1 MUST keep the last valid sketch while a value is incomplete.
C8: A-UI-1 MUST let the crank be turned in the sketch.
V1: 6, 30, 18 and 28 mm read "Crank-rocker · crank turns fully · rocker swings 43°".
