**Requirement.** Facing flattens a blank or removes the allowance from a casting. Passes follow the blank's real shape.

- The toolpath engine must cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall or a clamp is in the way.
- The toolpath engine must remove exactly the allowance, in the number of passes or the depth per pass that the member chose.
- The toolpath engine must keep the tool out of neighbouring walls and report the strip that it could not face.
- The toolpath engine must approach the first cut from outside the stock.

**Rationale.** The casting tutorial faces 2 mm in two passes (SRC-22#p14, SRC-22#p15). Running past the edge avoids a ridge. The overlap is assumed.

**Verification.** GoogleTest with a flat blank and with a face that is beside a wall. The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
