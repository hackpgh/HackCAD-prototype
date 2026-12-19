---
id: TC-2
title: Names that are refused
verifies: [C5, C6, C11]
---

Qt Test, shell.

**Given** the project of TC-1 with a second sketch, Sketch 2, and a second part, Part 2.

**When** Sketch 2 is renamed to "", to "   ", to "sketch 1 " and then to "Hinge"; Part 2 is renamed to "PART 1".

**Then** the first two show "A name can't be empty" under the open field and Enter keeps it open; the third shows "Another sketch is called Sketch 1"; the fourth is accepted; "PART 1" shows "Another part is called Part 1"; the field's accessible name is "New name of Sketch 2" and each reason is announced; the project changes only with "Hinge".
