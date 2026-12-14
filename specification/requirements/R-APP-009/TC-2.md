---
id: TC-2
title: Switching changes nothing stored
verifies: [C1]
---

GoogleTest, core.

**Given** a project in inch fractions with a length of exactly 25 mm.
**When** the unit is switched to mm, to decimal inches and back to fractions.
**Then** the stored length is bit-identical after each switch, and the final document text equals the first.
