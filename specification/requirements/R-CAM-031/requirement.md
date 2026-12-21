---
id: R-CAM-031
title: Grayscale image to relief body
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 31
source: [F-CAM-7.AC1, F-CAM-7.C1, F-CAM-7.C3]
constrained_by: [A-CAM-1, A-XCH-1, A-KERN-1]
design: [DLG-CAM-05.E1, DLG-CAM-05.E2, DLG-CAM-05.E3, DLG-CAM-05.E4, DLG-CAM-05.E5, DLG-CAM-05.E6, DLG-CAM-05.S2, DLG-CAM-05.S3, DLG-CAM-05.S4, DLG-CAM-05.I2]
requires: [R-CAM-002]
hash: 1a3a274dcf10
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST read PNG, JPEG and TIFF pictures in 8 and 16 bits.
C2: A-XCH-1 MUST turn colours into grey by luminance.
C3: A-XCH-1 MUST keep all 16 bits where they exist.
C4: A-CAM-1 MUST set the depth in proportion to the grey value between 0 and the maximum depth, with white high by default, and black high when chosen.
C5: A-CAM-1 MUST keep the picture's proportions unless the member unlinks width and height.
C6: A-CAM-1 MUST refuse a width, a height or a depth that is not greater than zero.
C7: A-CAM-1 MUST refuse a depth plus base that is greater than the stock's thickness.
C8: A-CAM-1 MUST apply smoothing and edge fade without exceeding the original highest and lowest depth.
C9: A-CAM-1 MUST make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat or a singly curved face.
C10: A-XCH-1 MUST refuse a file that cannot be read, is empty or has more than 100 million pixels, with the reason, and leave the project unchanged.
V1: A black-to-white ramp gives an even slope from the full depth to zero.
