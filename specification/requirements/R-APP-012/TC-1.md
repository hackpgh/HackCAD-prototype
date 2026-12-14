---
id: TC-1
title: Expected text
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** the title "Fillet crashes", the notes "Picked 3 edges.\nIt closed.", version 0.1.0 build 412, Windows 11 23H2, "Intel UHD 620" with an unknown driver, and the workspace Model.
**When** the report is built twice.
**Then** both texts are identical; they begin with the two lines of notes; the "System" section has the lines "App: 0.1.0 (build 412)", "System: Windows 11 23H2", "Graphics: Intel UHD 620, driver unknown" and "Workspace: Model".
