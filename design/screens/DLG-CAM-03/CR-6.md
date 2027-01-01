---
id: DLG-CAM-03.CR-6
target: DLG-CAM-03
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): says when no air-cut test confirms the machine, also in the question before the first cut"
pins: [definition@0.12.4]
from: 0e0774e30262
to: 06391fe89b15
---

## Clauses

@ S8 insert after S7
+ state machine untested: no air-cut test confirms the machine → in the warning colour above the files, that nobody has checked its directions, units and lengths on the machine itself, and to run that test before cutting; Save files stays available
@ I2 edit
~ Turning Dry run off before E8 is ticked asks "Cut for real on your first run?" with Keep dry run as the default and Cut for real as the other button; the {+question repeats S8 where it applies; the +}answer counts for this dialog only

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -28,2 +28,3 @@
   VStack(alignment: .leading, spacing: 10) {
+    Text("Nobody has checked the directions, units and lengths of this machine on the machine itself: no air-cut test confirms them. Run that test before you cut (Set up machine).").foregroundStyle(.red)
     HStack(spacing: 8) { Text("Shapeoko 3 XL · one file for each setup, with a pause for each bit").id("E1"); Callout(1) }
@@ -44,2 +45,4 @@
       Line(text: "( Machine Shapeoko 3 XL )")
+      Line(text: "( Nobody has checked the directions, units and lengths of this )")
+      Line(text: "( machine on the machine itself: no air-cut test confirms them. )")
       Line(text: "( Units millimeters )")
```
