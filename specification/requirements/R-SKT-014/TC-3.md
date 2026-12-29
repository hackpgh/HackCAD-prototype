---
id: TC-3
title: A bolt circle
verifies: [C3, C4]
---

Framework: GoogleTest, `sketch_pattern.around_a_centre`.

**Given** a circle at (20,0).

**When** it is patterned around (0,0) with a count of 6 over 360°, and then over 180°; a count of 0 is tried.

**Then** the copies are 60° apart, and then 36° apart from 0° to 180°; the count of 0 is refused.
