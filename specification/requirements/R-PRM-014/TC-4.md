---
id: TC-4
title: Untick a column
verifies: [C6, C8]
---

Framework: Qt Test.

**Given** the table with five columns, and a new project without parameters.

**When** dividers is unticked and undo is pressed; the Variants tab is opened in the new project.

**Then** the column is gone and then back with 0, 1, 0, 2; the new project shows "Name some sizes first".
