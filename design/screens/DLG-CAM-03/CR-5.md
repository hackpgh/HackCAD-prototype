---
id: DLG-CAM-03.CR-5
target: DLG-CAM-03
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): Choose the machine leads to Job setup, where the machine setup opens"
pins: [definition@0.12.4]
from: 9810384e5e52
to: 0e0774e30262
---

## Clauses

@ S2 edit
~ state machine not ready: values are missing → every missing value by name, with Choose the [-machine;-]{+machine, which opens Job setup, where+} Finish setup [-comes with-]{+opens+} the machine setup [-of DLG-CAM-04-]{+(DLG-CAM-04)+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**As built (#96).** The dialog grows with its content and does not block the window behind it. The setup of a machine (DLG-CAM-04) is not built yet (#97), so a machine with missing values is changed for another one in Job setup.
+**As built (#96).** The dialog grows with its content and does not block the window behind it. A machine with missing values is completed or changed for another one in Job setup.
```
