**Requirement.** Each view shows the edges you would see from that side as solid lines 0.5 mm wide, and the edges hidden behind the part as dashed lines 0.25 mm wide (3 mm dash, 1.5 mm gap on the paper, at any scale). Round edges stay true arcs. Edges where faces blend smoothly into each other are left out, and isometric views leave out hidden lines; both can be turned on per view. Circles get centre marks and cylinders a centre line. Reference bodies are not drawn unless asked for. A dragged view stays lined up with the view it came from; Alt frees it. Only views whose part changed are computed again.

**Rationale.** Hidden lines come from the geometry engine (SRC-15#p52). Line widths and dash lengths are assumed, in the proportions of ISO 128.

**Verification.** GoogleTest on solids with countable edges.
