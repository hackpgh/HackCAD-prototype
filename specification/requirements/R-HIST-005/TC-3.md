---
id: TC-3
title: A line drawn again gives a likely match
verifies: [C5, C6, C7, C9, C10]
---

GoogleTest `resolver.guesses_a_line_that_was_drawn_again`.

**Given** the plate of TC-1 at 80 × 40 × 10 mm.

**When** line-3 is deleted and line-9 is drawn in the same place; afterwards the deletion is undone.

**Then** the best candidate scores 0.84 (neighbours 3 of 5 names = 0.6; direction, position and size 1), the next best at most 0.63; the result is likely, the fillet is built on the same edge, the step is in state check, and the stored name still contains line-3. After the undo the result is found and the state built.
