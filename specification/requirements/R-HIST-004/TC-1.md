---
id: TC-1
title: Names of a simple part
verifies: [C1, C5]
---

GoogleTest `names.of_a_simple_part`.

**Given** a sketch with line-1 to line-4 (80 × 40 mm rectangle) and extrude-1 of 10 mm.

**When** the part is evaluated.

**Then** the six faces are `extrude-1/line-1/side` to `extrude-1/line-4/side`, `extrude-1/region(line-1,line-2,line-3,line-4)/start` and `…/end`; the twelve edges have twelve different names of two face names each, and the eight corners names of three.
