---
id: TC-3
title: Empty panels, reasons and choices
verifies: [C5, C6, C7]
---

Qt Test, shell.

**Given** a new project, and, in a project with a part, a test tool that puts a value field into the properties panel recommending "3 mm" with the reason "fits the M3 screw", asks "Use the size of the hole?" and offers the choices "Yes", "No" and "Always".
**When** each workspace is shown, and then the tool is started.
**Then** every text that says a panel, tree or list is empty ("No …", "Nothing …"; not the answer of a search) is followed by " · " and an action of at least two words; "fits the M3 screw" is under the value; and the three buttons are in the hint bar and report the one that is clicked.
