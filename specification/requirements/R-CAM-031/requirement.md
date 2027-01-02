---
id: R-CAM-031
title: Grayscale image to relief body
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 31
source: [F-CAM-7.AC1, F-CAM-7.C1, F-CAM-7.C3]
constrained_by: [A-CAM-1, A-XCH-1, A-KERN-1, A-API-1]
design: [DLG-CAM-05.E1, DLG-CAM-05.E2, DLG-CAM-05.E3, DLG-CAM-05.E4, DLG-CAM-05.E5, DLG-CAM-05.E6, DLG-CAM-05.E7, DLG-CAM-05.E8, DLG-CAM-05.S1, DLG-CAM-05.S2, DLG-CAM-05.S3, DLG-CAM-05.S4, DLG-CAM-05.S6, DLG-CAM-05.I1, DLG-CAM-05.I2, DLG-CAM-05.I3, DLG-CAM-05.I4]
requires: [R-CAM-002]
hash: f64c76cfca10
pins: [specification@0.21.4]
refs: [A-CAM-1, A-XCH-1]
---

C1: A-XCH-1 MUST read PNG pictures, and TIFF pictures that are plain or packed with LZW or Deflate, in 8 and 16 bits by itself, and take the pixels of a JPEG picture, in 8 bits, from a shell that can read one.
C2: A-XCH-1 MUST turn colours into grey by luminance (ITU-R BT.601), the same on every computer, and count what is see-through as black.
C3: A-XCH-1 MUST keep all 16 bits where they exist.
C4: A-CAM-1 MUST set the depth in proportion to the grey value between 0 and the maximum depth, with white high by default, and black high when chosen.
C5: A-CAM-1 MUST take the width from the middle of the first column to the middle of the last one, and keep the picture's proportions unless the member unlinks width and height.
C6: A-CAM-1 MUST refuse a width, a height, a depth or a base that is not greater than zero.
C7: A-CAM-1 MUST refuse a depth plus base that is greater than the stock's thickness, when one is given.
C8: A-CAM-1 MUST apply smoothing up to a quarter and edge fade up to half of the shorter side, without exceeding the original highest and lowest depth.
C9: A-CAM-1 MUST make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat face, on a cylinder or on a cone; without a face it lies under the XY plane, with its middle at the origin.
C10: A-XCH-1 MUST refuse a file that cannot be read, is empty or has more than 100 million pixels, with the reason, and leave the project unchanged.
C11: A-CAM-1 MUST keep the samples of the picture in the project, at most 1 048 576 of them, and nothing else of the file, so that a relief is rebuilt and changed without it.
C12: A-CAM-1 MUST tell how far the relief is off the samples at most, and on what share of its area it is more than 0.05 mm off.
C13: A-CAM-1 MUST say in the panel, in a milling job and with the G-code that a relief is not milled yet.
V1: A black-to-white ramp gives an even slope from the full depth to zero.
