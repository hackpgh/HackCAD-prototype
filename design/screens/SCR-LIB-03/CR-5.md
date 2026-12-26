---
id: SCR-LIB-03.CR-5
target: SCR-LIB-03
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: 9eea34d12ef2
to: e5b910dbd2ff
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -65,7 +65,2 @@
             }
-            HStack(spacing: 10) {
-              SampleCard(picture: "SCR-LIB-03/table.svg", name: "Coffee table", owner: "HackCAD", type: "Woodworking")
-              SampleCard(picture: "SCR-LIB-03/nightlight.svg", name: "Night light board", owner: "HackCAD", type: "Electronics")
-              SampleCard(picture: "SCR-LIB-03/sideplate.svg", name: "Cast side plate", owner: "HackCAD", type: "Machining")
-            }
           }
```
