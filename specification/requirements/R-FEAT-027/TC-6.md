---
id: TC-6
title: Small files that ask for much work
verifies: [C10]
---

GoogleTest.

**Given** an SVG file with 19,000 rules for one class and 20,000 elements of that class, and files in which an element with a very long transform, style, class, path or comment is used 20,000 times.

**When** each is read.

**Then** each is refused with "This drawing takes too long to read: its style sheet is too large, or it repeats its parts too often."; drawings with 20,000 shapes styled as Illustrator and Inkscape do it, and one part used 50,000 times, are read.

Automated: core tests `Drawing.work_for_styles_and_copies_has_one_limit` and `Drawing.large_drawings_with_ordinary_styles_are_read`.
