---
id: R-DRW-011
title: Datums and basic geometric tolerances
status: active
version: pending
rev: 1
page: REQ.DRW
slot: reqs
order: 11
source: [F-DRW-4.C2, F-DRW-4.AC2, F-DRW-4.AC4]
constrained_by: [A-DRW-1, A-NAME-1, M-DRW-1]
design: [SCR-DRAW-01.E8, SCR-DRAW-01.S6]
requires: [R-DRW-004]
hash: 51a7825e0ab0
pins: [specification@0.21.1]
refs: [A-DRW-1]
---

C1: A-DRW-1 MUST let a face or the axis of a cylinder be a datum, lettered A, B, C and on in order, skipping I, O and Q, each letter used once per part.
C2: A-DRW-1 MUST offer flatness, circularity, perpendicularity, parallelism, position and runout, and refuse one that does not apply to the picked geometry: flatness on a plane only, circularity on a round face only.
C3: A-DRW-1 MUST require at least one datum for perpendicularity, parallelism, position and runout, and allow none for flatness and circularity.
C4: A-DRW-1 MUST draw the frame with the symbol, the value, with ⌀ before it for the position, perpendicularity or parallelism of an axis, and up to three datum letters.
C5: A-DRW-1 MUST refuse a value that is not greater than 0.
C6: A-DRW-1 MUST keep a frame whose face or datum is gone, shown in amber, and leave it out of exports until it is repaired.
C7: A-DRW-1 MUST refuse perpendicularity to a first datum that the face is not square to, parallelism to one it is not parallel to, a runout whose first datum is not a round face, and a datum that is the face itself or is in the frame twice.
C8: A-DRW-1 MUST name in small text on a sheet with frames or datums the standard they follow, "Geometric tolerances and datums: ASME Y14.5-2018".
V1: Each characteristic accepts and refuses the right geometry, and frames read and follow correctly.
