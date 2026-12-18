---
id: TC-3
title: No glyph over another
verifies: [C4]
---

Framework: Qt Test.

**Given** a sketch of 40 rules: five rectangles of 60 × 40, 40 × 26, 30 × 20, 20 × 13 and 12 × 8 mm in a row 186 mm long, each with its four corners joined and its sides level or upright, the left sides of the first two measured by a length instead; zoomed from 5 px/mm, where its shortest side is 40 px and every mark is drawn, out in steps until it is about 150 px across, and in again.

**When** the view is drawn at each step.

**Then** no two drawn glyph boxes overlap, no glyph box overlaps a drawn dimension label, and every glyph that is drawn lies within two glyph boxes of its geometry; the glyphs and sizes drawn and the marks counted as left out make 40 at each step; zoomed in again, every glyph is back, and the rules are those of before.
