---
id: TC-1
title: Found after a size change
verifies: [C1, C2, C3, C11, C13]
---

GoogleTest `resolver.finds_after_a_size_change`.

**Given** an 80 × 40 × 10 mm plate (line-1 to line-4; line-3 is the 80 mm back edge) with fillet-2 on the top back edge {`…/end`, `extrude-1/line-3/side`}; the kernel adapter shuffles its lists on each call.

**When** the width becomes 120 mm and the thickness 25 mm.

**Then** the reference is found, the fillet lies on the top back edge, and the stored fingerprint now holds length 120 mm and the new diagonal.
