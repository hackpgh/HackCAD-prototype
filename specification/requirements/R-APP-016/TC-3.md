---
id: TC-3
title: Empty panels, reasons and choices
verifies: [C5, C6, C7]
---

Qt Test, shell.

**Given** a new project, and a test tool that recommends the value 3 with the reason "fits the M3 screw" and offers the choices "Yes", "No" and "Always".
**When** every panel in each workspace is opened, and then the tool is started.
**Then** every empty panel has a text of at least two words and an action; "fits the M3 screw" is under the value; and the three buttons are in the hint bar and report the one that is clicked.
