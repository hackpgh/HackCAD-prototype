---
id: R-ELEC-013.CR-1
target: R-ELEC-013
kind: correction
version: pending
date: 2026-12-31
issue: "#118"
summary: "as built (#118): Assist leaves connections to parts that are not on the board and names them, and offers unlocking or a second layer until jumpers are built"
from: e31e07e9be3d
to: 9a684fdbe02b
---

## Clauses

@ C3 edit
~ A-ELEC-1 MUST insert the template as an independent board that can be edited, with new IDs and without name clashes in the project's [-netlist.-]{+netlist; its GND joins the project's net of that name.+}
@ C4 edit
~ A-UI-1 MUST suggest KiCad once per board when the netlist connections on the board go over 50, with Link a KiCad file and Not now, without stopping the member's work.{+ Link a KiCad file is disabled until linking is built (#117).+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can link a KiCad file or carry on.
+HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can carry on; linking a KiCad file comes with #117. The template is inserted from the card Game controller of Add board.
 
```
