---
id: TC-1
title: Which tabs
verifies: [C1, C2]
---

Qt Test, shell.

**Given** a new project of each type.
**When** the tabs are read, and Ctrl/Cmd+1 to 5 are pressed in turn.
**Then** 3D print has five tabs ending in Print and the others have four; each shortcut opens its tab; and Ctrl/Cmd+5 does nothing in a machining project.
