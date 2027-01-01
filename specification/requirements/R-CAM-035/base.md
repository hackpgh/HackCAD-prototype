---
id: R-CAM-035
title: Isolation cuts around copper
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 35
source: [F-CAM-8.C1, F-CAM-8.C2, F-CAM-8.AC3, F-CAM-8.AC5]
constrained_by: [A-CAM-1, A-XCH-1, A-ELEC-1]
design: [SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.S1, SCR-CAM-05.A1]
requires: [R-CAM-014]
hash: 3230cc079277
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST accept copper, hole and outline layers from a board, or from imported SVG or DXF files assigned to those roles.
C2: A-CAM-1 MUST report an open outline by layer and place.
C3: A-CAM-1 MUST work out the width of one pass as tip width + 2 x depth x tan(angle / 2).
C4: A-CAM-1 MUST cut the first pass so that its inner edge follows the copper, and further passes outwards with the chosen overlap, so that n passes clear w + (n - 1) x w x (1 - overlap); the defaults are 3 passes and 50%.
C5: A-CAM-1 MUST NOT remove copper that belongs to a trace or pad by more than 0.02 mm.
C6: A-CAM-1 MUST mark every gap between different nets that is narrower than one pass, with both widths.
C7: A-CAM-1 MUST leave such a gap uncut.
C8: A-CAM-1 MUST treat it as a finding that blocks posting.
C9: A-CAM-1 MUST offer an owned bit, or a smaller depth down to the copper's thickness plus 0.03 mm, that would fit the narrowest gap, if there is one.
C10: A-CAM-1 MUST refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
V1: After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
<!-- file: TC-1.md -->
---
id: TC-1
title: Width of the cut
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a 30 degree bit with a 0.1 mm tip at 0.1 mm depth.

**When** one and three passes with 50% overlap are made.

**Then** they clear 0.154 mm and 0.307 mm, each within 0.001.
<!-- file: TC-2.md -->
---
id: TC-2
title: Night-light copper
verifies: [C1, C2, C5]
---

**Runner.** GoogleTest (core)

**Given** the board's copper from the board itself, as SVG and as DXF.

**When** isolation is made from each.

**Then** the three paths are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: A narrow gap
verifies: [C6, C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** two nets 0.12 mm apart and the same bit.

**When** isolation is made.

**Then** the gap is marked with 0.12 and 0.154 mm, it is not cut, posting is blocked, and a depth of 0.065 mm is not offered because it still needs 0.135 mm.
<!-- file: TC-4.md -->
---
id: TC-4
title: Bad input
verifies: [C1, C2, C10]
---

**Runner.** GoogleTest (core)

**Given** an outline layer with a 0.3 mm gap, and depths of 0.01 and 0.8 mm.

**When** a job is requested.

**Then** the layer and the place are named, and both depths are refused.
<!-- file: prose.md -->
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
