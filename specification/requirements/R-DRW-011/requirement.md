---
id: R-DRW-011
title: Datums and basic geometric tolerances
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 11
source: [F-DRW-4.C2, F-DRW-4.AC2, F-DRW-4.AC4]
constrained_by: [A-DRW-1, A-NAME-1, M-DRW-1]
design: [SCR-DRAW-01.E8, SCR-DRAW-01.S6]
requires: [R-DRW-004]
hash: ab99815bcb2d
pins: [specification@0.10.15]
---

C1: A-DRW-1 MUST let a face or the axis of a cylinder be a datum, lettered A, B, C and on in order, skipping I, O and Q, each letter used once per part.
C2: A-DRW-1 MUST offer flatness, circularity, perpendicularity, parallelism, position and runout, and refuse one that does not apply to the picked geometry: flatness on a plane only, circularity on a round face only.
C3: A-DRW-1 MUST require at least one datum for perpendicularity, parallelism, position and runout, and allow none for flatness and circularity.
C4: A-DRW-1 MUST draw the frame with the symbol, the value, with ⌀ before it for the position of an axis, and up to three datum letters.
C5: A-DRW-1 MUST refuse a value that is not greater than 0.
C6: A-DRW-1 MUST keep a frame whose face or datum is gone, shown in amber, and leave it out of exports until it is repaired.
V1: Each characteristic accepts and refuses the right geometry, and frames read and follow correctly.
