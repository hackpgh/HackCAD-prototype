---
id: TC-5
title: Small openings, blind cuts and copper that is not known
verifies: [C13, C14, C15]
---

**Runner.** GoogleTest (core)

**Given** boards with square openings of 3, 4, 5 and 6 mm and a bit of 1.5875 mm; a job with a typed depth less than the board's thickness; and a board whose body was changed in Model while its isolation is switched off.

**When** their jobs are made and posted.

**Then** the small openings get the tabs that fit, and a piece that is left without tabs is named with its place (at 3 mm no piece is left); the notes name each cut that does not go through; the changed board gives no file, and the reason says that nobody knows whether the cut goes into copper.
