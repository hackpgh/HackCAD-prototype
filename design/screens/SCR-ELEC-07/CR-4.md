---
id: SCR-ELEC-07.CR-4
target: SCR-ELEC-07
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the hint bar says the first step in one sentence, and the pin map says that no analog pin is free with the first action beside it (#120)"
pins: [definition@0.12.4]
from: 7f2e024ccfcc
to: 1980cde911bb
---

## Clauses

@ S4 edit
~ state no free pin: → "No free analog [-pin.-]{+pin+} [-Add-]{+· add+} an [-ADC."-]{+ADC"+} with Add

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,3 +6,3 @@
 WindowAndStates(title: "pocket-arcade — HackCAD") window: {
-AppWindow(type: "Electronics", units: "mm · 0.01", selected: "22 to route", hint: "Choose a pin in the table, then what it is wired to. Or choose a preset.") tools: {
+AppWindow(type: "Electronics", units: "mm · 0.01", selected: "22 to route", hint: "Choose a pin in the table, then what it is wired to, or choose a preset.") tools: {
   ToolSets()
@@ -89,3 +89,3 @@
   OtherState(when: "No free analog pin for a part", width: 260) {
-    VBoxLayout(spacing: 6) { Text("No free analog pin. Add an ADC."); HBoxLayout { PushButton("Add"); Spacer() } }
+    VBoxLayout(spacing: 6) { Text("No free analog pin · add an ADC"); HBoxLayout { PushButton("Add"); Spacer() } }
   }
```
