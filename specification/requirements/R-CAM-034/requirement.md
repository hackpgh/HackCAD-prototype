---
id: R-CAM-034
title: Lost detail and relief calculation time
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 34
source: [F-CAM-7.AC3, F-CAM-7.AC4, F-CAM-7.C5]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E8, SCR-CAM-01.S3]
requires: [R-CAM-033]
hash: 92e7097fb1f4
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST recommend the largest finishing bit that keeps at least 95% of the relief's area within 0.1 mm, from the bits that the space owns.
C2: A-CAM-1 MUST mark the places where the chosen bit leaves more than 0.1 mm.
C3: A-CAM-1 MUST offer the next smaller bit that is owned.
C4: A-CAM-1 MUST calculate a relief of 300 x 300 mm at 0.1 mm in under 60 s on the minimum hardware.
C5: A-CAM-1 MUST calculate in the background with its progress.
C6: A-CAM-1 MUST stop within 1 s when cancelled.
C7: A-CAM-1 MUST keep a cancelled operation as "not calculated" without a partial path.
V1: Fine engraving in a relief is marked as lost with a 6 mm ball nose, and not with a 1 mm one.
