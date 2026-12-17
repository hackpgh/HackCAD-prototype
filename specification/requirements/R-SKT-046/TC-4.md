---
id: TC-4
title: Conflicts and the selection keep their marks
verifies: [C5, C8]
---

Framework: Qt Test.

**Given** the sketch of TC-3 with one pair of rules in conflict, zoomed out as there, with the filter Show all.

**When** nothing is selected; then one short line is selected; then the pointer rests on another short line; then the filter is set to Show dimensions.

**Then** the conflict's glyphs are drawn in every case; the glyphs of the selected line, and then also those of the hovered line, are drawn although their curves are short; with Show dimensions only the conflict's glyphs are drawn of all glyphs, and the count in the hint bar counts no glyph that the filter hides.
