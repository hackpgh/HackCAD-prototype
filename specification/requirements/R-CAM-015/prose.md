**Requirement.** Facing flattens a blank or removes the allowance from a casting. Passes follow the blank's real shape.

- The toolpath engine must cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall is in the way.
- The toolpath engine must remove exactly the allowance, in the number of passes or the depth per pass that the member chose, must not take a bit deeper than its cutting length and must warn when a pass is deeper than the bit is known to take.
- The toolpath engine must keep the tool out of neighbouring walls and report the strip that it could not face; the tool stays 0.5 mm off a wall.
- The toolpath engine must approach the first cut from outside the stock, and must make no path when the tool cannot get to all of the face from there.

**Rationale.** The casting tutorial faces 2 mm in two passes (SRC-22#p14, SRC-22#p15). Running past the edge avoids a ridge. The overlap and the 0.5 mm are assumed. The app does not know where clamps are, so a path can run through one until they can be described. A face is not proposed from the model: only the member knows whether the top of the blank is rough.

**Verification.** GoogleTest with a flat blank, with a face that is beside a wall and with random faces, walls and bits. The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
