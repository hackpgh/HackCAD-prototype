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
