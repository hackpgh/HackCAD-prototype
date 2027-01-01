---
id: SCR-CAM-04.CR-5
target: SCR-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the sheet says when no air-cut test confirms the machine"
pins: [definition@0.12.4]
from: 00ece0a07bab
to: 55ae5ab13dfd
---

## Clauses

@ S3 insert after S2
+ state machine untested: no air-cut test confirms the machine → a sentence in bold below the title that nobody has checked its directions, units and lengths on the machine itself, and to run that test before cutting

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -13,2 +13,3 @@
         Text("These files run in air above the blank, with the spindle off. They cut nothing.")
+        Text("Nobody has checked the directions, units and lengths of this machine on the machine itself: no air-cut test confirms them. Run that test before you cut (Set up machine).").bold()
         Text("Files, in this order").bold()
```
