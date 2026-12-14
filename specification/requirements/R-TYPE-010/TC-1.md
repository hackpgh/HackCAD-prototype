---
id: TC-1
title: Appears and disappears
verifies: [C1, C2, C4]
---

Qt Test, shell.

**Given** a woodworking project with the 3D print tool set and two bodies with the process cut.
**When** one body is set to print; Print is opened; and the body is set back to cut.
**Then** there is no Print tab at first; it appears as the fifth tab while Model stays current; and it is gone at the end with Model open.
