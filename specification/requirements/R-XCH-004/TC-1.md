---
id: TC-1
title: Round trip
verifies: [C1, C2, C5, C6]
---

GoogleTest, core, reading the file back with HackCAD's own zip and XML reader.

**Given** the bodies "Shell" (slot 1, silver #C0C0C0), "Wing" (slot 2, white #FFFFFF) and "Pin" (no slot).
**When** they are exported and read back.
**Then** there are three objects with these names in millimetres; slots 1, 2 and 1; the standard colours match; and the metadata holds the project name and version and no folder.
