---
id: TC-4
title: Renumber tools
verifies: [C7, C8, C9]
---

**Runner.** Qt Test (shell)

**Given** operations that use T1, T2, T3 and T5, with files already posted.

**When** Renumber tools is clicked.

**Then** the tools read T1 to T4 in the order of use in the list and on the setup sheet, and the posted files are marked as no longer matching.
