---
id: TC-1
title: Bins step 1 creates a 3D print project
verifies: [C1, C2, C6, C7]
---

**Given** the app at its start screen with empty settings (Qt Test, `acceptance.S7.01`).
**When** the script clicks 3D print, leaves the tool sets off, types `bit-bins` and clicks Create.
**Then** the Model tab is showing with an empty viewport, and the core reports project type `print3d`, name `bit-bins`, units `mm`, no tool sets and no parts.
