---
id: TC-5
title: The count, and nothing changes in the sketch
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the sketch of TC-3 saved, with one glyph hidden in the rule list and the filter Show all.

**When** it is zoomed out as there, then back to where every mark is drawn; then a sketch with a single rule on a 5 mm line is opened at 4 px/mm.

**Then** zoomed out, the hint bar reads "N marks hidden at this zoom" with N the number of marks the filter shows but the view leaves out, and its tooltip is "Zoom in to see them, or select a shape to see its marks"; zoomed in the text is gone; the saved file, the rules, the hidden glyph and the filter are the same as before; the sketch with one rule reads "1 mark hidden at this zoom".
