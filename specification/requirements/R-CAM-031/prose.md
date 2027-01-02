**Requirement.** The shade of each pixel becomes a depth. The relief that results is a body like any other, so it can be trimmed or combined with a pocket.

- The importer and exporter must read PNG pictures, and TIFF pictures that are plain or packed with LZW or Deflate, in 8 and 16 bits by itself, and take the pixels of a JPEG picture from a shell that can read one; it must turn colours into grey by luminance, the same on every computer, and must keep all 16 bits where they exist.
- The toolpath engine must set the depth in proportion to the grey value between 0 and the maximum depth, with white high by default, and black high when chosen.
- The toolpath engine must take the width from the middle of the first column to the middle of the last one, must keep the picture's proportions unless the member unlinks width and height, and must refuse a width, a height, a depth or a base that is not greater than zero.
- The toolpath engine must refuse a depth plus base that is greater than the stock's thickness, when one is given.
- The toolpath engine must apply smoothing up to a quarter and edge fade up to half of the shorter side, without exceeding the original highest and lowest depth.
- The toolpath engine must make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat face, on a cylinder or on a cone. Without a face it lies under the XY plane, with its middle at the origin.
- The importer and exporter must refuse a file that cannot be read, is empty or has more than 100 million pixels, with the reason, and leave the project unchanged.
- The toolpath engine must keep the samples of the picture in the project, at most 1 048 576 of them, and nothing else of the file, so that a relief is rebuilt and changed without it.
- The toolpath engine must tell how far the relief is off the samples, and must say wherever a relief could be expected to be milled that it is not milled yet.

**Rationale.** A 16-bit picture avoids visible steps (SRC-16#p25): over 10 mm, 8 bits give steps of 0.04 mm. White high and the pixel limit are assumed. The project keeps samples and not the file, because a file can hold a place, a name or a date, and because every system unpacks a JPEG a little differently. The body is one smooth surface and not a facet for each pixel, because the kernel takes seconds and gigabytes for a few thousand facets; the page Reliefs of the implementation site has the measurements.

**Verification.** GoogleTest uses generated pictures with known values and damaged files, and files written by another program. A black-to-white ramp gives an even slope from the full depth to zero.
