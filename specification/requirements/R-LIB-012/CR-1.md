---
id: R-LIB-012.CR-1
target: R-LIB-012
kind: revision
version: pending
date: 2026-12-25
issue: "#65"
summary: "as built (#65): parts are dragged into the view with a red ghost of the cut, the mode is a chip on the tree row, and a machine is a library part with its travel box"
from: 7aff1b1cbe3c
to: 29385ff48c78
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** The machines in the space's profile can be inserted as references, for example to build a stand for one. Such a body shows the outside of the machine, its feet, and a dashed see-through box for the space in which its moving parts travel. HackCAD names the parts of the project that reach into that box. A machine can only be a reference, so it never gets into parts lists or exports. The Shapeoko 3 XL is the first one, with its source named; its measures are taken from the maker's documents when it is made.
+**Requirement.** The machines in the space's profile can be inserted as references, for example to build a stand for one. Such a body shows the outside of the machine, its feet, and a dashed see-through box for the space in which its moving parts travel. HackCAD names the parts of the project that reach into that box. A machine can only be a reference, so it never gets into parts lists or exports. The Shapeoko 3 XL is the first one, with its source named; its outside size and bed are the maker's, its travel is that of the machine data (R-CAM-004), and its feet, the height of its bed and the place of the travel above it are estimates, which its source says.
+
+As built (#65), a machine is a part of the library with the machine data of M-LIB-1 F13, on the shelf Machines; the space's profile has no machines yet, so the shelf offers those of the library only. The bodies that reach into the travel box are named in the view and in the machine's menu, and the box is then amber.
 
```
