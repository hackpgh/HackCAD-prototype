**Requirement.** A pocket is cleared in layers from the inside out, with a gentle way in. The bit never passes outside the pocket's wall. Corners and slots it cannot enter are reported, not skipped in silence.

- The toolpath engine must keep the tool inside the pocket's boundary, with no more than 0.02 mm of cut outside it.
- The toolpath engine must clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
- The toolpath engine must cut in layers no deeper than the depth per pass, which is the published one of the tool for the material or the one that the member typed (R-CAM-007), and which can never exceed the tool's cutting length; without either it asks for one and makes no path.
- The toolpath engine must enter each layer by a ramp or a helix of at most 3 degrees, and must only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
- The toolpath engine must leave islands standing and end on the pocket's exact depth and wall, within 0.02 mm.
- The toolpath engine must report material that the tool cannot reach, with the place and the narrowest width, and must report "no safe path" when the tool does not fit at all.

**Rationale.** The offsets are worked out in the program itself, from the lines and arcs of the pocket's edge: every way round is measured from the edge and not from the way before it, so that small errors do not add up, and arcs stay arcs. Clipper2, which was planned for this (SRC-15#p43), works on polygons, so that arcs would have become short straight pieces, and would have been one more library to carry. A depth per pass of half a diameter was assumed first; it would have stood beside the published numbers of R-CAM-007 as a second answer. A straight plunge with a bit that cannot cut at its centre burns or breaks it. **Assumed:** 40%, 3 degrees, and the 0.02 mm tolerance.

**Verification.** GoogleTest sweeps the tool along the path and compares the cut with the pocket, on rectangles, islands and slots that are too narrow. A measured pocket has the right depth and walls, and the bit's path never leaves it.
