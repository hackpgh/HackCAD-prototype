---
id: TC-3
title: Save the result
verifies: [C4, C6]
---

Qt Test.

**Given** printer.slip = 0.2 and six uses of Slip in the project.

**When** the piece marked 0.25 is picked.

**Then** the profile has 0.25, "Test fit" and today's date; all six openings have grown; the hint bar says "6 places updated".
