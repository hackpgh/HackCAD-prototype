---
id: DLG-CAM-04.CR-9
target: DLG-CAM-04
kind: revision
version: pending
date: 2026-12-31
issue: 125
summary: A machine can be marked for circuit boards, so Mill this board takes it without asking (#125)
pins: [definition@0.12.4]
from: 0eec5d55322b
to: 5f84420aedb3
---

## Clauses

@ E13 insert after E12
+ Circuit boards | member | "Does it mill the circuit boards here? Mill this board then takes it without asking." Yes or No, on the step with the bit changes; no machine has Yes before a member says so, and a copy of a machine starts without it. It is shared with the machine, and it does not undo the air-cut test

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -122,2 +122,10 @@
       }
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 6) {
+          Text("Does it mill the circuit boards here? Mill this board then takes it without asking.")
+          HStack(spacing: 14) { RadioButton("Yes"); RadioButton("No", checked: true) }
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E13")
+        Callout(13)
+      }
     }
```
