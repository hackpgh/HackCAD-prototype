---
id: SCR-ELEC-06.CR-3
target: SCR-ELEC-06
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the drawings of the wiring list and the pin map show their other states beside the window (#120)"
pins: [definition@0.12.4]
from: 47a123a5682b
to: ef76f586ba5b
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -3,4 +3,5 @@
 import "hackcad/elec"
-@Screen(title: "camera-slider — HackCAD", id: "SCR-ELEC-06", device: .wide)
+@Screen(title: "camera-slider — HackCAD", id: "SCR-ELEC-06", device: .fit, chrome: "none")
 
+WindowAndStates(title: "camera-slider — HackCAD") window: {
 AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click a pin, then where it goes. Or choose a preset.") tools: {
@@ -68,2 +69,3 @@
   RollbackBar()
+}
 } states: {
@@ -85,3 +87,3 @@
         ["3", "ESP23 GPIO 8", "LS1 DIN", "", "No part called ESP23. Did you mean ESP32?"]
-      ], rowHeaders: false)
+      ])
       HBoxLayout { Spacer(); PushButton("Cancel"); PushButton("Add 2 connections") }
```
