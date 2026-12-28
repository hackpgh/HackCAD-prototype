---
id: TC-3
title: Correct the words
verifies: [C4, C6]
---

Framework: GoogleTest.

**Given** the text STOP, engraved 0.25 mm deep.

**When** the words become HOLD.

**Then** the engraving shows four letters, and its volume is the area of HOLD's outlines times 0.25 within 0.1%.

Automated: core test `SketchText.a_feature_made_from_it_follows_new_words`; shell test `viewport_sketch_text_test`, `theOutlinesAreAProfile`.
