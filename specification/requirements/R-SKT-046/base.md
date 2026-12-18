---
id: R-SKT-046
title: Marks and size labels give way where the sketch is too small to read
status: active
version: 0.11.0
rev: 0
page: REQ.SKT
slot: reqs
order: 46
source: [F-SKT-3.C7, F-SKT-3.AC7]
constrained_by: [A-DOC-1, A-REND-1, A-UI-1]
requires: [R-SKT-018, R-SKT-032]
design: [SCR-SKETCH-01.E5, SCR-SKETCH-01.E14, SCR-SKETCH-01.S9]
hash: 26810b6f5a89
---

C1: A-REND-1 MUST leave out the glyph of a rule while the shortest curve the rule ties is shorter than 36 px on screen at 100 % interface scale, growing with the scale, where a point counts as the shortest curve that ends at it.
C2: A-REND-1 MUST leave out a dimension, its label, lines and arrows, while the length it measures is shorter than 24 px on screen, a radius or a diameter counting by its diameter and an angle by the shorter of its two lines.
C3: A-REND-1 MUST bring back a glyph left out by C1 only at 40 px or more, and a dimension left out by C2 only at 28 px or more.
C4: A-REND-1 MUST NOT draw a glyph over another glyph or over a dimension label, and MUST leave out a glyph that finds no free place within two glyph boxes of its geometry.
C5: A-REND-1 MUST draw the marks of rules in conflict, and those of the selected and the hovered shapes, whatever C1, C2 and C4 leave out.
C6: A-UI-1 MUST show in the hint bar, left of the mark filter, "1 mark hidden at this zoom" or "N marks hidden at this zoom" while C1, C2 or C4 leave marks out, with the tooltip "Zoom in to see them, or select a shape to see its marks", and nothing while none is left out.
C7: A-DOC-1 MUST NOT change a rule, a hidden glyph or the member's filter when a mark is left out or comes back.
C8: A-REND-1 MUST apply C1 to C6 only to the marks that the filter of R-SKT-018 shows.
V1: A sketch of 40 rules is zoomed out from 1:1 until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.
<!-- file: TC-1.md -->
---
id: TC-1
title: Glyphs of short curves give way
verifies: [C1, C3]
---

Framework: Qt Test.

**Given** a 60 × 30 mm rectangle with its horizontal, vertical and perpendicular rules, at 100 % interface scale, zoomed so that its short side is 50 px on screen.

**When** the view is zoomed out until the short side is 30 px, then in until it is 38 px, then 42 px.

**Then** at 50 px all glyphs are drawn; at 30 px and at 38 px the glyphs of the short sides are left out and those of the long sides (60 px and 76 px) are drawn; at 42 px all are drawn again. At 200 % interface scale the same happens at twice the pixel sizes.
<!-- file: TC-2.md -->
---
id: TC-2
title: Short dimensions give way
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a 100 mm line with a length dimension and a 10 mm circle with a diameter dimension, zoomed so that the line is 200 px on screen.

**When** the view is zoomed out until the circle is 20 px across, then in until it is 26 px, then 30 px.

**Then** at 20 px and 26 px the diameter's label, lines and arrows are not drawn while the line's dimension is; at 30 px the diameter is drawn again.
<!-- file: TC-3.md -->
---
id: TC-3
title: No glyph over another
verifies: [C4]
---

Framework: Qt Test.

**Given** a sketch of 40 rules zoomed out until it is about 150 px across.

**When** the view is drawn.

**Then** no two drawn glyph boxes overlap, no glyph box overlaps a drawn dimension label, and every glyph that is drawn lies within two glyph boxes of its geometry.
<!-- file: TC-4.md -->
---
id: TC-4
title: Conflicts and the selection keep their marks
verifies: [C5, C8]
---

Framework: Qt Test.

**Given** the sketch of TC-3 with one pair of rules in conflict, zoomed out as there, with the filter Show all.

**When** nothing is selected; then one short line is selected; then the pointer rests on another short line; then the filter is set to Show dimensions.

**Then** the conflict's glyphs are drawn in every case; the glyphs of the selected line, and then also those of the hovered line, are drawn although their curves are short; with Show dimensions only the conflict's glyphs are drawn of all glyphs, and the count in the hint bar counts no glyph that the filter hides.
<!-- file: TC-5.md -->
---
id: TC-5
title: The count, and nothing changes in the sketch
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the sketch of TC-3 saved, with one glyph hidden in the rule list and the filter Show all.

**When** it is zoomed out as there, then back to 1:1.

**Then** zoomed out, the hint bar reads "N marks hidden at this zoom" with N the number of marks the filter shows but the view leaves out, and its tooltip is "Zoom in to see them, or select a shape to see its marks"; at 1:1 the text is gone; the saved file, the rules, the hidden glyph and the filter are the same as before.
<!-- file: prose.md -->
**Requirement.** When a sketch is zoomed out, its marks give way rather than pile up. A rule's glyph is left out while the shortest curve it ties is under 36 px on screen, and a dimension while what it measures is under 24 px. They come back at 40 px and 28 px, a little later than they went, so a mark at the edge does not flicker while zooming. No glyph is drawn over another glyph or a label; one that finds no free place near its geometry is left out. The marks of a conflict, and those of the shapes the member selects or points at, always stay. The hint bar says how many marks are left out.

Leaving a mark out is only drawing: the rules, the marks hidden in the rule list and the member's filter stay as they are. The filter of R-SKT-018 comes first, and only what it shows is thinned out and counted.

**Rationale.** The developer saw the marks of a zoomed-out sketch overlap into a heap (SRC-37). A mark beside a curve shorter than two marks cannot say which curve it belongs to, and a label longer than what it measures cannot be read beside it; those are the thresholds. Selecting a shape is the way to see its marks without zooming.

**Verification.** A sketch of 40 rules is zoomed out from 1:1 until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.

- TC-1 (Qt Test): Glyphs of short curves give way.
- TC-2 (Qt Test): Short dimensions give way.
- TC-3 (Qt Test): No glyph over another.
- TC-4 (Qt Test): Conflicts and the selection keep their marks.
- TC-5 (Qt Test): The count, and nothing changes in the sketch.
