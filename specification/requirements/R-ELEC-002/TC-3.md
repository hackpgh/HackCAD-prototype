---
id: TC-3
title: The menu entry waits for a part
verifies: [C7]
---

Qt Test (`tests/shell/circuit_export_mode_test.cpp`).

**Given** an electronics project without parts, and a project of another type.

**When** the File menu is looked at, then a part is added.

**Then** the entry is absent in the other project, grey with "The circuit has no parts yet." while there is no part, and enabled after the first part.
