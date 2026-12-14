**Requirement.** Instead of etching, a V-bit cuts the copper away around every trace and pad. The width of the cut depends on the bit's angle, its tip and the depth. Where two traces are closer than that width, the bit would cut into copper, so the gap is marked and not cut in silence.

- The toolpath engine must accept copper, hole and outline layers from a board, or from imported SVG or DXF files assigned to those roles, and must report an open outline by layer and place.
- The toolpath engine must work out the width of one pass as tip width + 2 x depth x tan(angle / 2).
- The toolpath engine must cut the first pass so that its inner edge follows the copper, and further passes outwards with the chosen overlap, so that n passes clear w + (n - 1) x w x (1 - overlap); the defaults are 3 passes and 50%.
- The toolpath engine must not remove copper that belongs to a trace or pad by more than 0.02 mm.
- The toolpath engine must mark every gap between different nets that is narrower than one pass, with both widths, must leave such a gap uncut, and must treat it as a finding that blocks posting.
- The toolpath engine must offer an owned bit, or a smaller depth down to the copper's thickness plus 0.03 mm, that would fit the narrowest gap, if there is one.
- The toolpath engine must refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.

**Rationale.** An uncut gap is a short circuit, so it has to block posting (SRC-16#p26). **Assumed:** 3 passes, 50% overlap, the depth limits, and a tip of 0.1 mm for the night light's 30° V-bit; its source gives no tip width (SRC-21#p2).

**Verification.** GoogleTest works out widths by formula and floods the copper after the cut to look for connections. After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
