---
id: TC-2
title: The hint moves on
verifies: [C2, C4]
---

Qt Test, shell.

**Given** an empty project with nothing selected.
**When** S is pressed; then the Top plane is clicked; then Extrude is started with nothing selected.
**Then** the hint asks for a plane or face; within 100 ms of the click it names the first drawing action; and Extrude, started once the sketch is finished, asks for a region and ends with " · E", with no dialog open.
