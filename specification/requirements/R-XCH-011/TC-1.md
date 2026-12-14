---
id: TC-1
title: Size and shape
verifies: [C1, C2, C5, C6]
---

GoogleTest, core, and an SVG parser in CI.

**Given** the 100 × 60 mm plate with 5 mm corner radii and two 6 mm holes, and the engraved word LEFT.
**When** its face is exported.
**Then** the root has `width="100mm"`, `height="60mm"` and `viewBox="0 0 100 60"`; there are two circles of radius 3; the outline is one closed path with four arcs; and there is no `‹text›` element.
