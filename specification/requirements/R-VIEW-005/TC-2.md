---
id: TC-2
title: Open, act, close
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** the two references "Case openings" (linked) and "Logo", and an open sketch.
**When** B is pressed, "Case openings" is hidden with its eye button, "Logo" is copied into the sketch, which takes its reference away, and the pointer leaves the block.
**Then** the list showed both with their source; the hidden one is no longer drawn and the pill reads "1 REF · 2 free"; the sketch has Logo's lines; and the block is collapsed at the end.
