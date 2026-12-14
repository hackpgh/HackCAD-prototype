---
id: TC-4
title: The question in the app
verifies: [C4]
---

Qt Test, shell.

**Given** the start screen and a file of a newer format.
**When** it is opened and "Cancel" chosen; then it is opened again and "Open" chosen.
**Then** the question names the HackCAD version that made the file and says that it can be opened; after "Cancel" the start screen is still there; after "Open" the project is open.
