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
pins: [specification@0.21.4]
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
<!-- file: TC-1.md -->
---
id: TC-1
title: A ramp
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** an 8-bit and a 16-bit picture of 256 x 64 pixels running from black to white, 100 mm wide and 10 mm deep.

**When** a relief is made from each.

**Then** pixel value 128 of 255 is 4.98 mm below the top within 0.01, the 8-bit steps are 0.039 mm, the 16-bit one has finer steps where the picture does, and black high turns the slope round.
<!-- file: TC-2.md -->
---
id: TC-2
title: Sizes
verifies: [C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a 200 x 100 pixel picture and 19 mm stock.

**When** the width is set to 100 mm; a depth of 0, and then a depth of 15 mm with a base of 6 mm, are set.

**Then** the height becomes 50 mm, and both depths are refused with the reason.
<!-- file: TC-3.md -->
---
id: TC-3
title: A body like any other
verifies: [C8, C9]
---

**Runner.** GoogleTest (core)

**Given** the ramp with smoothing and a 5 mm edge fade.

**When** it is trimmed to a circle and a pocket is cut into it.

**Then** the result is a valid body, and no point is above 0 or below -10 mm before the pocket.
<!-- file: TC-4.md -->
---
id: TC-4
title: Damaged files
verifies: [C10]
---

**Runner.** GoogleTest (core)

**Given** a text file renamed to .png, a picture cut off half way, and one of 20000 x 20000 pixels.

**When** each is imported.

**Then** each is refused with its own reason, and the project is unchanged.
<!-- file: prose.md -->
**Requirement.** The shade of each pixel becomes a depth. The relief that results is a body like any other, so it can be trimmed or combined with a pocket.

- The importer and exporter must read PNG, JPEG and TIFF pictures in 8 and 16 bits, must turn colours into grey by luminance, and must keep all 16 bits where they exist.
- The toolpath engine must set the depth in proportion to the grey value between 0 and the maximum depth, with white high by default, and black high when chosen.
- The toolpath engine must keep the picture's proportions unless the member unlinks width and height, and must refuse a width, a height or a depth that is not greater than zero.
- The toolpath engine must refuse a depth plus base that is greater than the stock's thickness.
- The toolpath engine must apply smoothing and edge fade without exceeding the original highest and lowest depth.
- The toolpath engine must make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat or a singly curved face.
- The importer and exporter must refuse a file that cannot be read, is empty or has more than 100 million pixels, with the reason, and leave the project unchanged.

**Rationale.** A 16-bit picture avoids visible steps (SRC-16#p25): over 10 mm, 8 bits give steps of 0.04 mm. White high and the pixel limit are assumed.

**Verification.** GoogleTest uses generated pictures with known values and damaged files. A black-to-white ramp gives an even slope from the full depth to zero.
