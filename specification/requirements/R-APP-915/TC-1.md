---
id: TC-1
title: A missing or reworded element fails
verifies: [C3, C4, C6]
---

**Given** the main window, with SCR-SHELL-02.E13 listed as built and SCR-SHELL-02.E8 not listed (Qt Test).
**When** the check runs, then again after the "Edit" menu is renamed, then again after the object name is removed.
**Then** the first run passes and lists E8 as not built yet; the second and third fail and name SCR-SHELL-02.E13.
