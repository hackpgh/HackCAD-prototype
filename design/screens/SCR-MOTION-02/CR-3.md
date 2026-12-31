---
id: SCR-MOTION-02.CR-3
target: SCR-MOTION-02
kind: revision
version: pending
date: 2026-12-30
issue: "#109"
summary: "As built: the check of the teeth and the motor under a gear"
pins: [definition@0.12.4]
from: 58af1c72f79e
to: 84a4b9052468
---

## Clauses

@ E6 replace
- Check mesh | gear link | Runs one full turn and reports. Not built yet (#109)
+ Check mesh | gear link | "Check mesh" looks at one full turn and says "No tooth collisions in a full turn." or where teeth run into each other or lose contact; a change of the gears marks the result as out of date; "Change the gears" opens DLG-MOTION-01
@ E7 replace
- Drive this gear | gear's right-click menu | Motor list, with the slot length, ±1.5 mm by default. Not built yet (#109)
+ Drive this gear | gear's right-click menu, or "Drive a gear" at the link | The motors of the library that turn, "Room to move" for the length of the slots, ± 1.5 mm by default, and "On the side of the gear"; one click adds the motor, its holes, the bore of the gear and the drive

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -49,3 +49,4 @@
             VStack(spacing: 0) { PopupRow(line: "NEMA 17", on: true); PopupRow(line: "N20 motor") }.frame(width: 160)
-            HStack(spacing: 6) { Text("Slot length"); LineEdit("±1.5 mm").frame(width: 76) }
+            PopupRow(line: "Room to move  ▸ ± 1.5 mm")
+            PopupRow(line: "On the side of the gear")
           }
@@ -70,3 +71,3 @@
         .id("E2")
-        HStack(spacing: 6) { PushButton("Check mesh").id("E6"); Callout(6) }
+        HStack(spacing: 6) { PushButton("Check mesh").id("E6"); Callout(6); PushButton("Change the gears"); PushButton("Drive a gear") }
         Text("✓ No tooth collisions in a full turn").foregroundStyle(.green)
```
