**Requirement.** Two pins in the margin put the blank back in the same place after it is turned over. The pins must lie on the flip axis, because only points on that line stay where they are.

- The toolpath engine must turn the blank by 180 degrees about the stock's centre line parallel to X or to Y, so that a flip on X takes (x, y, z) to (x, -y, -z) measured from the stock's centre.
- The toolpath engine must place two pins on the flip axis, one in each margin, with a default diameter of 6.35 mm, and with at least 3 mm of material between a hole and both the stock's edge and the part.
- The toolpath engine must refuse to place pins when the margin is narrower than the pin's diameter plus 6 mm, giving the margin that is needed.
- The toolpath engine must make drilling the pin holes the first operation of the first setup, through the stock and 6 mm into the spoilboard.
- The toolpath engine must work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
- The toolpath engine must treat a failed pin check as a reason that blocks posting; a turned setup after the first that has no two pins must count as failed.
- The toolpath engine must move the outline cut to the last setup and cut it last there when it places pins.
- The toolpath engine must not give a path to a cut that comes closer than 1 mm to a pin, must name the pin, and for an outline must name the margin that the bit needs.
- The toolpath engine must refuse a typed pin hole that leaves less than 3 mm to the edge of the blank or to the side of the part; it must take a pin that stands in the part and say that its hole stays there.
- The toolpath engine must give all pins of a job one diameter, and must say how long a pin may be: 6 mm in the spoilboard and half the thickness of the blank.

**Rationale.** The flip axis and the pins are easy to get wrong (UF-27, SRC-20#p26), and an error ruins the second side. The 3 mm wall, the 6 mm depth in the spoilboard, the 0.05 mm tolerance, the 1 mm between a bit and a pin and the longest pin are assumed. As built (#94), the margin of the third clause has room for the pin but not always for the bit of the outline beside it: a 1/4 in pin and a 1/4 in bit take 0.658 in, so that the router table's 1/2 in margin holds the pins and its outline gets no path until the margin is wider or the bit narrower. Two pins that lie evenly about the middle also fit when the blank is turned about the other axis; the marked front edge and the sentence of R-CAM-018 are what guards against that.

**Verification.** GoogleTest works through the router table's numbers, moves a pin off the axis, and checks random blanks, parts, zeros, turns and pins with a separate calculation. The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.
