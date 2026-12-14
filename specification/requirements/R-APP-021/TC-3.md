---
id: TC-3
title: Skip, leave and continue
verifies: [C6, C7]
---

Qt Test, shell.

**Given** the test tutorial.
**When** all three steps are skipped in one run and done by hand in another; and in a third run the member leaves at step 2, restarts the app and clicks "Continue".
**Then** the first two models are equal in volume and feature list; the third run continues at step 2 with the rectangle present.
