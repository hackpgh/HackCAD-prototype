---
id: TC-3
title: The three choices
verifies: [C4, C5]
---

Qt Test, shell.

**Given** recovery data for `bracket` with 7 changes since the last save.
**When** the app starts and "Decide later" is clicked; it restarts and "Restore" is clicked; then, with fresh data, "Open last saved version" is clicked.
**Then** the dialog names "bracket" and "7 changes" each time and the start screen's buttons are disabled behind it; after "Decide later" the data still exists; after "Restore" the project shows "Unsaved changes"; after the last, the document equals the saved file and the data is gone.
