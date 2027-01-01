---
id: TC-5
title: Shapes that are not read
verifies: [C11]
---

**Runner.** GoogleTest (core)

**Given** a top layer with a pad and, one at a time, a DXF hatch, a tilted circle, a region, a line of uneven width, an SVG shape with a clip path or a mask, a dimension, and a half transparent shape; the style rule `g path{fill:none;...}`, a path that ends at a mistake and the colour `var(--gap)`; and a hole layer with a hatch, the rule and the path.

**When** it is imported.

**Then** the first six are refused with the kind, and the hatch with its place at 20, 10 mm; so are the rule with its selector, the path and the colour; the dimension, the half transparent shape and what is among the holes are named in a note.
