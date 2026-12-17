**Requirement.** Two corners on one side cannot take up more than the side's length. When a value is too large, the corners and the side turn red, the field says "Too large: the corners take more than their side", and the panel offers the largest value that fits, for example "Largest that fits: 52.5" for two equal corners on a 105 mm side. Clicking it fills it in. The former value stays in force until then.

A round of radius r takes r / tan(θ/2) off each side of a corner with the inside angle θ, which is simply r at a square corner; a chamfer takes its distance. The largest value allows for this and for the values of the other groups, and is rounded down so that it always fits. If a later change makes the shape smaller than its corners allow, the change is kept and the corner group is marked instead.

**Rationale.** The example of 60 mm corners on a 105 mm side is SRC-18's. A number that works is more useful than "invalid radius". Keeping the later change follows SRC-15: an edit is never blocked by what depends on it.

**Verification.** For each fixture shape the proposed value is accepted, and a value one display step larger is refused.

- TC-1 (Qt Test): 60 on a side of 105.
- TC-2 (GoogleTest): Another group on the same side.
- TC-3 (GoogleTest): Corners that are not square.
- TC-4 (GoogleTest): The shape shrinks later.
