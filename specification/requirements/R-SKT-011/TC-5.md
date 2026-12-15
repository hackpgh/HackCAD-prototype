---
id: TC-5
title: Curves that cut each other
verifies: [C1, C7]
---

Framework: GoogleTest, `SketchRegions.curves_that_cut_each_other_make_the_smallest_areas`.

**Given** two circles with a radius of 10 mm whose centres are 10 mm apart, and a rectangle with a line across it that goes past both edges.

**When** the regions are computed.

**Then** the circles give three regions, whose areas add up to what the two circles cover, the rectangle gives two, and there is no crossing.
