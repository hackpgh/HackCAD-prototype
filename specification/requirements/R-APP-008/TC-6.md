---
id: TC-6
title: Projects without a file, and several at once
verifies: [C4, C8]
---

Qt Test, shell.

**Given** recovery data of a project that was never saved; then data of `bracket` and, one minute younger, of `shelf`.
**When** the app starts and "Discard" is clicked, answered first with "Cancel" and the next time with "Discard"; then it starts with the two projects and "Restore" is clicked.
**Then** the data is still there after "Cancel" and gone after "Discard"; the dialog asks about `shelf` first, and `bracket` is left for the next start.
