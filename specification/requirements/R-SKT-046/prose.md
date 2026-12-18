**Requirement.** When a sketch is zoomed out, its marks give way rather than pile up. A rule's glyph is left out while the shortest curve it ties is under 36 px on screen (a circle counts by its diameter), and a dimension while what it measures is under 24 px. They come back at 40 px and 28 px, a little later than they went, so a mark at the edge does not flicker while zooming. No glyph is drawn over another glyph or a label; one that finds no free place near its geometry is left out. The marks of a conflict, and those of the shapes the member selects or points at, always stay. The hint bar says how many marks are left out.

Leaving a mark out is only drawing: the rules, the marks hidden in the rule list and the member's filter stay as they are. The filter of R-SKT-018 comes first, and only what it shows is thinned out and counted.

**Rationale.** The developer saw the marks of a zoomed-out sketch overlap into a heap (SRC-37). A mark beside a curve shorter than two marks cannot say which curve it belongs to, and a label longer than what it measures cannot be read beside it; those are the thresholds. Selecting a shape is the way to see its marks without zooming.

**Verification.** A sketch of 40 rules is zoomed out from where every mark is drawn until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.

- TC-1 (Qt Test): Glyphs of short curves give way.
- TC-2 (Qt Test): Short dimensions give way.
- TC-3 (Qt Test): No glyph over another.
- TC-4 (Qt Test): Conflicts and the selection keep their marks.
- TC-5 (Qt Test): The count, and nothing changes in the sketch.
- TC-6 (Qt Test): The count shortens first, then the filter's words.
