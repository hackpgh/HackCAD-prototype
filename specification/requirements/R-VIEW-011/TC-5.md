---
id: TC-5
title: Asking changes nothing
verifies: [C8, C10]
---

GoogleTest, core, through the C interface.

**Given** a saved project with a box with an 8 mm hole cut through it (HackCAD has no fillet yet; the cut stands in for it).
**When** 100 measurements are asked, then the cut is deleted and the former edge of the hole is measured, by the name the first answer gave it.
**Then** after the 100 the command log has the same length and the document is still unmodified; the last query returns an error naming the missing edge, with no value.

Test: `measure_view_test` `asking_changes_nothing`.
