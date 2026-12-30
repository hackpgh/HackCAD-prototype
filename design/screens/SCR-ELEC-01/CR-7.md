---
id: SCR-ELEC-01.CR-7
target: SCR-ELEC-01
kind: correction
version: pending
date: 2026-12-30
issue: "#127"
summary: "As built: the message about a new connection names its two ends, and the mockup has it with its Undo button (#127)"
pins: [definition@0.12.4]
from: 2ee22cc373a4
to: abd6f26786f2
---

## Clauses

@ S8 edit
~ state new in the circuit: a wire, solder or a mended strip joined pins that the circuit did not connect → the message under the board reads, for example, "The circuit [-has-]{+now+} [-a-]{+joins+} [-new-]{+U1.D2+} [-connection:-]{+and+} [-D2:-]{+U1.D3,+} [-U1-]{+which+} [-to-]{+it+} [-U1."-]{+did not before."+} with the button "Undo"

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -102,2 +102,5 @@
   }
+  OtherState(when: "A wire is new in the circuit", width: 420) {
+    HBoxLayout { Label("The circuit now joins U1.D2 and U1.D3, which it did not before."); PushButton("Undo") }
+  }
   OtherState(when: "Promote menu", width: 130) { Label("Milled board"); Label("Perfboard") }
```
