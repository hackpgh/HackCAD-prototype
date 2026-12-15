---
id: TC-6
title: Names of the target and of the printer
verifies: [C8, C10, C11]
---

Framework: GoogleTest.

**Given** a set with inner = grid - 2 * wall, whose wall is not in the set; a set with fit_w = 20 + printer.slip, copied with slip 0.2.

**When** the first is pasted in a project with Wall = 2; the second in one without a printer, and in one whose printer has slip 0.3.

**Then** inner uses Wall; fit_w is 20.2 and 20.3; the list named Wall and the value that was written out.
