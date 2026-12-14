**Requirement.** Two pins in the margin put the blank back in the same place after it is turned over. The pins must lie on the flip axis, because only points on that line stay where they are.

- The toolpath engine must turn the blank by 180 degrees about the stock's centre line parallel to X or to Y, so that a flip on X takes (x, y, z) to (x, -y, -z) measured from the stock's centre.
- The toolpath engine must place two pins on the flip axis, one in each margin, with a default diameter of 6.35 mm, and with at least 3 mm of material between a hole and both the stock's edge and the part.
- The toolpath engine must refuse to place pins when the margin is narrower than the pin's diameter plus 6 mm, giving the margin that is needed.
- The toolpath engine must make drilling the pin holes the first operation of the first setup, through the stock and 6 mm into the spoilboard.
- The toolpath engine must work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
- The toolpath engine must treat a failed pin check as a reason that blocks posting.
- The toolpath engine must move the outline cut to the last setup and cut it last there.

**Rationale.** The flip axis and the pins are easy to get wrong (UF-27, SRC-20#p26), and an error ruins the second side. The 3 mm wall, the 6 mm depth in the spoilboard and the 0.05 mm tolerance are assumed.

**Verification.** GoogleTest works through the router table's numbers and moves a pin off the axis. The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.
