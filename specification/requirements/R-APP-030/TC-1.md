---
id: TC-1
title: From damaged file to saved project
verifies: [C1, C2, C3, C4]
---

Framework: Qt Test.

**Given** a project whose recovery copy has ten changes and whose journal has three more, and whose file was then cut off in the middle.

**When** it is opened from Recent, with Open… and by a drop on the window; then "Open last autosave" is chosen and the project saved.

**Then** each way shows the reason and the choice with the time; the project has all thirteen changes and no file name; saving asks for a place; the damaged file has the same bytes as before; the recovery data goes only after the save.
