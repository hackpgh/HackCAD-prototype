---
id: R-CAM-031.CR-1
target: R-CAM-031
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): reliefs from depth pictures and models as one smooth body, with its limits, its own PNG and TIFF readers, JPEG through the shell, and the note that a relief is not milled yet"
from: 1a3a274dcf10
to: 28a61c61fd47
---

## Clauses

@ meta.constrained_by
- [A-CAM-1, A-XCH-1, A-KERN-1]
+ [A-CAM-1, A-XCH-1, A-KERN-1, A-API-1]
@ meta.design
- [DLG-CAM-05.E1, DLG-CAM-05.E2, DLG-CAM-05.E3, DLG-CAM-05.E4, DLG-CAM-05.E5, DLG-CAM-05.E6, DLG-CAM-05.S2, DLG-CAM-05.S3, DLG-CAM-05.S4, DLG-CAM-05.I2]
+ [DLG-CAM-05.E1, DLG-CAM-05.E2, DLG-CAM-05.E3, DLG-CAM-05.E4, DLG-CAM-05.E5, DLG-CAM-05.E6, DLG-CAM-05.E7, DLG-CAM-05.E8, DLG-CAM-05.S1, DLG-CAM-05.S2, DLG-CAM-05.S3, DLG-CAM-05.S4, DLG-CAM-05.S6, DLG-CAM-05.I1, DLG-CAM-05.I2, DLG-CAM-05.I3, DLG-CAM-05.I4]
@ C1 replace
- A-XCH-1 MUST read PNG, JPEG and TIFF pictures in 8 and 16 bits.
+ A-XCH-1 MUST read PNG pictures, and TIFF pictures that are plain or packed with LZW or Deflate, in 8 and 16 bits by itself, and take the pixels of a JPEG picture, in 8 bits, from a shell that can read one.
@ C2 replace
- A-XCH-1 MUST turn colours into grey by luminance.
+ A-XCH-1 MUST turn colours into grey by luminance (ITU-R BT.601), the same on every computer, and count what is see-through as black.
@ C5 edit
~ A-CAM-1 MUST{+ take the width from the middle of the first column to the middle of the last one, and+} keep the picture's proportions unless the member unlinks width and height.
@ C6 edit
~ A-CAM-1 MUST refuse a width, a [-height-]{+height, a depth+} or a [-depth-]{+base+} that is not greater than zero.
@ C7 edit
~ A-CAM-1 MUST refuse a depth plus base that is greater than the stock's [-thickness.-]{+thickness, when one is given.+}
@ C8 edit
~ A-CAM-1 MUST apply smoothing {+up to a quarter +}and edge fade{+ up to half of the shorter side,+} without exceeding the original highest and lowest depth.
@ C9 edit
~ A-CAM-1 MUST make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat [-or-]{+face, on+} a [-singly-]{+cylinder+} [-curved-]{+or+} [-face.-]{+on a cone; without a face it lies under the XY plane, with its middle at the origin.+}
@ C11 insert after C10
+ A-CAM-1 MUST keep the samples of the picture in the project, at most 1 048 576 of them, and nothing else of the file, so that a relief is rebuilt and changed without it.
@ C12 insert after C11
+ A-CAM-1 MUST tell how far the relief is off the samples at most, and on what share of its area it is more than 0.05 mm off.
@ C13 insert after C12
+ A-CAM-1 MUST say in the panel, in a milling job and with the G-code that a relief is not milled yet.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** an 8-bit and a 16-bit picture of 256 x 64 pixels running from black to white, 100 mm wide and 10 mm deep.
+**Given** an 8-bit and a 16-bit picture of 256 x 64 pixels running from black to white, and a 16-bit one of 1024 pixels, 100 mm wide and 10 mm deep.
 
@@ -12,2 +12,2 @@
 
-**Then** pixel value 128 of 255 is 4.98 mm below the top within 0.01, the 8-bit steps are 0.039 mm, the 16-bit one has finer steps where the picture does, and black high turns the slope round.
+**Then** pixel value 128 of 255 is 4.98 mm below the top within 0.01, the 8-bit steps are 0.039 mm, a 16-bit ramp of 1024 pixels has steps of less than 0.01 mm, and black high turns the slope round.
--- a/prose.md
+++ b/prose.md
@@ -2,12 +2,14 @@
 
-- The importer and exporter must read PNG, JPEG and TIFF pictures in 8 and 16 bits, must turn colours into grey by luminance, and must keep all 16 bits where they exist.
+- The importer and exporter must read PNG pictures, and TIFF pictures that are plain or packed with LZW or Deflate, in 8 and 16 bits by itself, and take the pixels of a JPEG picture from a shell that can read one; it must turn colours into grey by luminance, the same on every computer, and must keep all 16 bits where they exist.
 - The toolpath engine must set the depth in proportion to the grey value between 0 and the maximum depth, with white high by default, and black high when chosen.
-- The toolpath engine must keep the picture's proportions unless the member unlinks width and height, and must refuse a width, a height or a depth that is not greater than zero.
-- The toolpath engine must refuse a depth plus base that is greater than the stock's thickness.
-- The toolpath engine must apply smoothing and edge fade without exceeding the original highest and lowest depth.
-- The toolpath engine must make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat or a singly curved face.
+- The toolpath engine must take the width from the middle of the first column to the middle of the last one, must keep the picture's proportions unless the member unlinks width and height, and must refuse a width, a height, a depth or a base that is not greater than zero.
+- The toolpath engine must refuse a depth plus base that is greater than the stock's thickness, when one is given.
+- The toolpath engine must apply smoothing up to a quarter and edge fade up to half of the shorter side, without exceeding the original highest and lowest depth.
+- The toolpath engine must make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat face, on a cylinder or on a cone. Without a face it lies under the XY plane, with its middle at the origin.
 - The importer and exporter must refuse a file that cannot be read, is empty or has more than 100 million pixels, with the reason, and leave the project unchanged.
+- The toolpath engine must keep the samples of the picture in the project, at most 1 048 576 of them, and nothing else of the file, so that a relief is rebuilt and changed without it.
+- The toolpath engine must tell how far the relief is off the samples, and must say wherever a relief could be expected to be milled that it is not milled yet.
 
-**Rationale.** A 16-bit picture avoids visible steps (SRC-16#p25): over 10 mm, 8 bits give steps of 0.04 mm. White high and the pixel limit are assumed.
+**Rationale.** A 16-bit picture avoids visible steps (SRC-16#p25): over 10 mm, 8 bits give steps of 0.04 mm. White high and the pixel limit are assumed. The project keeps samples and not the file, because a file can hold a place, a name or a date, and because every system unpacks a JPEG a little differently. The body is one smooth surface and not a facet for each pixel, because the kernel takes seconds and gigabytes for a few thousand facets; the page Reliefs of the implementation site has the measurements.
 
-**Verification.** GoogleTest uses generated pictures with known values and damaged files. A black-to-white ramp gives an even slope from the full depth to zero.
+**Verification.** GoogleTest uses generated pictures with known values and damaged files, and files written by another program. A black-to-white ramp gives an even slope from the full depth to zero.
```
