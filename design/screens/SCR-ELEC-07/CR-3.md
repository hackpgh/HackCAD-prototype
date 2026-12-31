---
id: SCR-ELEC-07.CR-3
target: SCR-ELEC-07
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the drawings of the wiring list and the pin map show their other states beside the window (#120)"
pins: [definition@0.12.4]
from: 3078397b6779
to: 7f2e024ccfcc
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -3,4 +3,5 @@
 import "hackcad/elec"
-@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-07", device: .wide)
+@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-07", device: .fit, chrome: "none")
 
+WindowAndStates(title: "pocket-arcade — HackCAD") window: {
 AppWindow(type: "Electronics", units: "mm · 0.01", selected: "22 to route", hint: "Choose a pin in the table, then what it is wired to. Or choose a preset.") tools: {
@@ -47,3 +48,3 @@
         ["GPIO 3", "digital, I²C clock", "ADC SCL", "ADC_SCL"]
-      ], selection: [0], rowHeaders: false).frame(maxWidth: .infinity).id("E1")
+      ], selection: [0]).frame(maxWidth: .infinity).id("E1")
     }
@@ -83,2 +84,3 @@
   RollbackBar()
+}
 } states: {
@@ -92,3 +94,3 @@
       ["D2", "digital", "S1 pin 1", "LAMP"], ["D9", "digital, PWM", "D1 anode", "LAMP"]
-    ], rowHeaders: false).foregroundStyle(.red)
+    ]).foregroundStyle(.red)
   }
```
