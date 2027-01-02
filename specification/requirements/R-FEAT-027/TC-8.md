---
id: TC-8
title: Hidden things and important styles
verifies: [C11]
---

**Runner.** GoogleTest (core)

**Given** DXF files with circles, a polyline and a hatch that are hidden by themselves, by a layer that is off or frozen, or on a paper layout; and SVG files with `!important` in rules and in a style, and with a style sheet in another file.

**When** each is read beside an ordinary outline.

**Then** the outline alone is drawn, and the hidden ones are named by kind and count with the place of the first; points of dimensions are not named; an important value wins over one that is not, and only for its own element; the style sheet in another file is named, but not when it stands in a comment.
