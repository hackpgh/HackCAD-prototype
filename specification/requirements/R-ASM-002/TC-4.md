---
id: TC-4
title: Open in place
verifies: [C7]
---

**Runner.** Qt Test (shell)

**Given** a folded Gantry.

**When** it is double-clicked, a plate is selected, and the group is closed.

**Then** the other parts are dimmed while it is open, and the row reads "Gantry" with its part count when folded.
