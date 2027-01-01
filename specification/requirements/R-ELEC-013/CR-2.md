---
id: R-ELEC-013.CR-2
target: R-ELEC-013
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): KiCad 9 and 10; what is not taken over is named; when a reload starts and waits; what a copy leaves out; Link a KiCad file works; the link is kept with the board"
from: 9a684fdbe02b
to: 73690beebd87
---

## Clauses

@ C4 edit
~ A-UI-1 MUST suggest KiCad once per board when the netlist connections on the board go over 50, with Link a KiCad file and Not now, without stopping the member's work. Link a KiCad file [-is-]{+opens+} [-disabled-]{+Add+} [-until-]{+board+} [-linking-]{+with+} [-is-]{+the+} [-built-]{+card+} [-(#117).-]{+for KiCad chosen.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can carry on; linking a KiCad file comes with #117. The template is inserted from the card Game controller of Add board.
+HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can carry on; Link a KiCad file opens Add board with that card chosen. The template is inserted from the card Game controller of Add board.
 
```
