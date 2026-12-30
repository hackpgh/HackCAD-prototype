---
id: R-CAM-030
title: Air-cut test and corrections
status: active
version: 0.3.0
rev: 1
page: REQ.CAM
slot: reqs
order: 30
source: [F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.C2, F-CAM-6.C3]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-04.E8, DLG-CAM-04.E9, DLG-CAM-04.S2, DLG-CAM-04.S3]
requires: [R-CAM-029, R-CAM-024]
hash: 71e79033f995
refs: [A-CAM-3, A-PROF-1]
pins: [specification@0.21.4]
---

C1: A-CAM-3 MUST write a test with a 50 mm square, a 50 mm circle and a 10 mm Z movement, with every point at least 10 mm above zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
C2: A-CAM-3 MUST refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 25 mm in Z).
C3: A-CAM-3 MUST be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
C4: A-PROF-1 MUST reverse an axis that the member reports as moving the wrong way.
C5: A-PROF-1 MUST correct an axis's scale by intended size / measured size when the difference is 5% or less.
C6: A-PROF-1 MUST refuse to correct a larger difference, sending the member back to the units.
C7: A-PROF-1 MUST record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, and the circle was round, all in the same test and after the last correction.
C8: A-PROF-1 MUST require a new test after any change to travel, units, axis directions, scales or the start block.
V1: A machine with X reversed passes on the second test, and its circle still runs in the right direction.
