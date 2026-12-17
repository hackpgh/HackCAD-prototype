---
id: TC-3
title: No glyph over another
verifies: [C4]
---

Framework: Qt Test.

**Given** a sketch of 40 rules zoomed out until it is about 150 px across.

**When** the view is drawn.

**Then** no two drawn glyph boxes overlap, no glyph box overlaps a drawn dimension label, and every glyph that is drawn lies within two glyph boxes of its geometry.
