---
id: TC-4
title: Thin strokes and deep text
verifies: [C6, C7]
---

Qt Test.

**Given** text with strokes of 0.3 mm, a 0.4 mm nozzle, and a 2 mm plate.

**When** it is engraved 0.5 mm and then 2 mm deep.

**Then** a warning names 0.3 mm; the second is refused with "This goes through the part".
