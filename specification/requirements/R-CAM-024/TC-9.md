---
id: TC-9
title: Where files go
verifies: [C21]
---

**Runner.** Qt Test (shell)

**Given** a space setting that names a CNC folder.

**When** a clean job is posted there, and then to a folder that the member chooses.

**Then** the dialog starts at the space's folder, and lists the saved names with Open folder each time.
