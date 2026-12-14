---
id: TC-3
title: Device lost or missing
verifies: [C5, C6]
---

Qt Test, shell, with a renderer that can be told to lose its device or to find none.

**Given** a project with unsaved changes.
**When** the device is lost; and, in a second run, none is found at start.
**Then** in the first run the model is drawn again within 2 s with the same camera; in the second "HackCAD can't use this computer's graphics" shows with a reason, and Ctrl/Cmd+S saves.
