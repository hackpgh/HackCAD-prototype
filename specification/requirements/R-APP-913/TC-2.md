---
id: TC-2
title: Nine tutorials run in one go
verifies: [C2, C3]
---

**Given** the release candidate on each of the three systems, with empty settings.
**When** `ctest -L acceptance -R full` runs.
**Then** nine cases pass on each system; each log shows its steps in order, one app session, and no project opened from a file.
