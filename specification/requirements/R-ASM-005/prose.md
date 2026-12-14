**Requirement.** Limits are numbers, parameters or values that a library part brings with it. A dragged part stops exactly at its limits.

- The assembly solver must accept a lowest and a highest limit for every free movement as a value with a unit, an expression, or a value of one of the joined parts such as slide.travel.
- The assembly solver must stop a dragged part at its limits within 0.001 mm or 0.001 degrees, and must not let a part spring past a limit when the pointer moves fast.
- The assembly solver must follow a changed parameter, and must move a part that is now outside its limits to the nearest limit and say so.
- The assembly solver must refuse a lowest limit above the highest, and keep the earlier values.
- The assembly solver must copy type and limits to other selected parts of the same source through Same as first, with each part's own faces.
- The assembly solver must move only what the joints allow when a part is dragged, taking along the parts fixed to it.

**Rationale.** One parameter sets the rail, the belt and the limits (SRC-27#p3, SRC-27#p12). The slide part "carries its own travel" (SRC-23#p15).

**Verification.** GoogleTest drags to and past the limits; the tutorial's step is an acceptance test. The carriage stops at 0 and 500, and at 700 after travel becomes 700.
