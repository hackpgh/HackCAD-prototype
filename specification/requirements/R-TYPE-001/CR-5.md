---
id: R-TYPE-001.CR-5
target: R-TYPE-001
kind: correction
version: pending
date: 2026-12-28
issue: "#83"
summary: "as built (#83): woodworking also has the shelf Router bases"
from: a3f9b5a8d2b6
to: 1b3efb7b7882
---

## Clauses

@ C4 edit
~ A-PROF-1 MUST order the shelves as follows: woodworking Lumber, Sheet goods, [-Hardware;-]{+Hardware, Router bases;+} 3D print Printer profiles, Hardware; electronics Boards, Controls, Power, Motion; machining Metal stock, Profiles, Motion, Hardware.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5,3 +5,3 @@
 | Units | inch fractions | mm | mm | decimal inches |
-| Shelves | Lumber, Sheet goods, Hardware | Printer profiles, Hardware | Boards, Controls, Power, Motion | Metal stock, Profiles, Motion, Hardware |
+| Shelves | Lumber, Sheet goods, Hardware, Router bases | Printer profiles, Hardware | Boards, Controls, Power, Motion | Metal stock, Profiles, Motion, Hardware |
 | Exports | PDF, CSV, DXF | STL, 3MF | G-code, STL | PDF, DXF, STEP |
```
