**Requirement.** A pocket is cleared in layers from the inside out, with a gentle way in. The bit never passes outside the pocket's wall. Corners and slots it cannot enter are reported, not skipped in silence.

- The toolpath engine must keep the tool inside the pocket's boundary, with no more than 0.02 mm of cut outside it.
- The toolpath engine must clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
- The toolpath engine must cut in layers no deeper than the depth per pass, which defaults to half of the tool's diameter and can never exceed the tool's cutting length.
- The toolpath engine must enter each layer by a ramp or a helix of at most 3 degrees, and must only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
- The toolpath engine must leave islands standing and end on the pocket's exact depth and wall, within 0.02 mm.
- The toolpath engine must report material that the tool cannot reach, with the place and the narrowest width, and must report "no safe path" when the tool does not fit at all.

**Rationale.** Clipper2 provides the offsets (SRC-15#p43). A straight plunge with a bit that cannot cut at its centre burns or breaks it. **Assumed:** 40%, half a diameter, 3 degrees, and the 0.02 mm tolerance.

**Verification.** GoogleTest sweeps the tool along the path and compares the cut with the pocket, on rectangles, islands and slots that are too narrow. A measured pocket has the right depth and walls, and the bit's path never leaves it.
