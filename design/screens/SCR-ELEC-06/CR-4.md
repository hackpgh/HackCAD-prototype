---
id: SCR-ELEC-06.CR-4
target: SCR-ELEC-06
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the hint bar says the first step in one sentence, and the pin map says that no analog pin is free with the first action beside it (#120)"
pins: [definition@0.12.4]
from: ef76f586ba5b
to: 3fa721e4d19e
---

## Clauses

@ S1 edit
~ state empty: → "Click a pin, then where it [-goes.-]{+goes,+} [-Or-]{+or+} choose a preset."

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,3 +6,3 @@
 WindowAndStates(title: "camera-slider — HackCAD") window: {
-AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click a pin, then where it goes. Or choose a preset.") tools: {
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click a pin, then where it goes, or choose a preset.") tools: {
   HBoxLayout(spacing: 0) { ToolButton("Model"); ToolButton("Motion"); ToolButton("Electronics", checked: true) }
```
