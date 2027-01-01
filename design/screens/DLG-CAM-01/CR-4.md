---
id: DLG-CAM-01.CR-4
target: DLG-CAM-01
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): New machine opens the machine setup, and Finish setup or Change setup is below the machine"
pins: [definition@0.12.4]
from: 5cb1d31384f1
to: 80c10e299b23
---

## Clauses

@ E1 edit
~ Machine | profiles, space library first | Drop-down with "Ready" or "Not ready: travel missing" beside each name, and "Missing" beside a machine that a job names and no library holds; New machine at the end{+ opens the machine setup (DLG-CAM-04); below it Finish setup for a machine that is not ready, or Change setup+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -37,2 +37,3 @@
     ComboBox(items: ["Shapeoko 3 XL · Ready", "New machine"], currentText: "Shapeoko 3 XL · Ready").id("E1")
+    HStack { PushButton("Change setup"); Spacer() }
     HStack(spacing: 6) { Text("Stock").bold(); Callout(2) }
```
