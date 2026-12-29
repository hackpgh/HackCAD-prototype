---
id: R-CAM-002
title: The blank and the machine's travel
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 2
source: [F-CAM-1.AC1, F-CAM-1.AC3]
constrained_by: [A-CAM-1, A-PROF-1, A-LIB-1]
design: [SCR-CAM-01.E6, DLG-CAM-01.E2, DLG-CAM-01.E3, DLG-CAM-01.S2, DLG-CAM-01.S3]
requires: [R-CAM-001]
hash: e99afa1c5a89
refs: [A-CAM-1, A-REND-1, A-UI-1]
pins: [specification@0.21.3]
---

C1: A-CAM-1 MUST offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, centred below the part, and a chosen body.
C2: A-CAM-1 MUST default the margin to 12.7 mm (1/2 in) in projects that use inches and 10 mm in others.
C3: A-CAM-1 MUST refuse a negative margin.
C4: A-CAM-1 MUST refuse a blank that does not contain the part on every side, naming the side and the shortfall.
C5: A-CAM-1 MUST refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes; a blank as large as the travel fits.
C6: A-CAM-1 MUST NOT turn the blank by itself to make it fit.
C7: A-CAM-1 MUST allow a job on a profile that has no travel yet, with the fit reported as unknown, never as fitting.
C8: A-UI-1 MUST keep Create job unavailable while the blank does not hold the part or does not fit the machine, with the reason beside the size.
C9: A-REND-1 MUST draw the blank as a translucent outline around the part.
V1: The 20 × 14 in top gives a 21 × 15 in blank that fits, and an oversized blank cannot become a job.
