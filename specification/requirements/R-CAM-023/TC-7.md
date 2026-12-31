---
id: TC-7
title: The dialog when blocked
verifies: [C12, C13]
---

**Runner.** Qt Test (shell)

**Given** a job whose pocket has no bit, on a machine without its Z travel, that nobody simulated.

**When** Post G-code is clicked.

**Then** three reasons with three buttons are shown, there is no Save files, and the first button opens the operation that it names.
