---
id: R-CAM-010
title: Pocket toolpaths
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 10
source: [F-CAM-2.C2, F-CAM-2.AC6]
constrained_by: [A-CAM-1, ADR-5]
design: [SCR-CAM-02.E8, SCR-CAM-02.S3]
requires: [R-CAM-009]
hash: 1060c433e331
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST keep the tool inside the pocket's boundary, with no more than 0.02 mm of cut outside it.
C2: A-CAM-1 MUST clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
C3: A-CAM-1 MUST cut in layers no deeper than the depth per pass, which defaults to half of the tool's diameter and can never exceed the tool's cutting length.
C4: A-CAM-1 MUST enter each layer by a ramp or a helix of at most 3 degrees.
C5: A-CAM-1 MUST only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
C6: A-CAM-1 MUST leave islands standing and end on the pocket's exact depth and wall, within 0.02 mm.
C7: A-CAM-1 MUST report material that the tool cannot reach, with the place and the narrowest width.
C8: A-CAM-1 MUST report "no safe path" when the tool does not fit at all.
V1: A measured pocket has the right depth and walls, and the bit's path never leaves it.
<!-- file: TC-1.md -->
---
id: TC-1
title: A rectangular pocket
verifies: [C1, C2, C3, C6]
---

**Runner.** GoogleTest (core)

**Given** a 60 x 40 x 9.525 mm pocket with 5 mm corner radii and a 6.35 mm flat bit.

**When** the path is made with the defaults.

**Then** there are 3 or more layers of at most 3.175 mm, the stepover is at most 2.54 mm, nothing is cut more than 0.02 mm outside, and the floor is at -9.525 within 0.02 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: The way in
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the same pocket with a tool that is not centre-cutting, and then a pocket 7 mm across with that tool.

**When** paths are made.

**Then** the first has only entries of 3 degrees or less; the second uses a helix or reports "no safe path", and never plunges straight down.
<!-- file: TC-3.md -->
---
id: TC-3
title: An island
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a 60 x 40 mm pocket with a 10 mm round island.

**When** the path is made.

**Then** the island keeps its diameter within 0.02 mm.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too narrow
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a pocket with a neck 5 mm wide, and a slot 5 mm wide, with a 6.35 mm bit.

**When** paths are made.

**Then** the first reports the neck's place and 5 mm; the second reports "no safe path" and produces no moves.
<!-- file: TC-5.md -->
---
id: TC-5
title: Bad settings
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** the pocket from TC-1 with a tool that has a 10 mm cutting length.

**When** a stepover of 0% and of 120%, and a depth per pass of 12 mm, are set.

**Then** each is refused, naming the allowed range.
<!-- file: prose.md -->
**Requirement.** A pocket is cleared in layers from the inside out, with a gentle way in. The bit never passes outside the pocket's wall. Corners and slots it cannot enter are reported, not skipped in silence.

- The toolpath engine must keep the tool inside the pocket's boundary, with no more than 0.02 mm of cut outside it.
- The toolpath engine must clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
- The toolpath engine must cut in layers no deeper than the depth per pass, which defaults to half of the tool's diameter and can never exceed the tool's cutting length.
- The toolpath engine must enter each layer by a ramp or a helix of at most 3 degrees, and must only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
- The toolpath engine must leave islands standing and end on the pocket's exact depth and wall, within 0.02 mm.
- The toolpath engine must report material that the tool cannot reach, with the place and the narrowest width, and must report "no safe path" when the tool does not fit at all.

**Rationale.** Clipper2 provides the offsets (SRC-15#p43). A straight plunge with a bit that cannot cut at its centre burns or breaks it. **Assumed:** 40%, half a diameter, 3 degrees, and the 0.02 mm tolerance.

**Verification.** GoogleTest sweeps the tool along the path and compares the cut with the pocket, on rectangles, islands and slots that are too narrow. A measured pocket has the right depth and walls, and the bit's path never leaves it.
