---
id: TC-2
title: Columns and cells
verifies: [C2, C4, C7]
---

Framework: Qt Test.

**Given** a project with grid, wall, magnets and a chosen printer.

**When** the list of columns is read; wall and magnets are ticked; wall * 2 and then 15 deg are typed in a cell of wall.

**Then** no printer value is offered; magnets has a switch; wall * 2 is refused as a loop and 15 deg as an angle.
