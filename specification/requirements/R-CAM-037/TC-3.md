---
id: TC-3
title: Wrong results
verifies: [C6, C7, C10]
---

**Runner.** GoogleTest (core)

**Given** files with 14 points, a NaN, a point 2 mm off the grid, and one at -2.4 mm, and one with a heading such as "Ypos Xpos Zpos"; and a grid smaller than the copper.

**When** each is loaded.

**Then** each is refused, and the point or the order of the columns is named; the last is refused for lying outside.
