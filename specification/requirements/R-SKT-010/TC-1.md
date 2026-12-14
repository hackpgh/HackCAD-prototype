---
id: TC-1
title: Nearly level
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** the Line tool.

**When** a line is drawn at 2.9° from level, 60 mm long, and then another, away from the first, at 3.1°.

**Then** the first has a horizontal rule and the glyph —, and is level; the second has no rule and keeps its angle.
