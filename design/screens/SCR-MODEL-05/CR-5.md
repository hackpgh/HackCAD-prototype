---
id: SCR-MODEL-05.CR-5
target: SCR-MODEL-05
kind: correction
version: 0.15.8
date: 2026-12-20
issue: "#45"
summary: "as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer"
pins: [definition@0.10.1]
from: 5ba45a8b2023
to: e266f0cbae1e
---

## Clauses

@ E7 replace
- Socket | section with "Part it holds", Depth and Fit | empty by default; not built yet, the panel has no Socket section.
+ Part it holds | drop-down: None, or a body of the project ("Extrude 2 · Pin") | shown only when one flat face is picked; when a body is chosen a Fit row (Clearance, Running, Slip, Press; Slip by default) appears and Distance reads Depth: OK makes a socket of that part in the face, sized with the printer's gap for the fit (SCR-MODEL-09).

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -29,11 +29,5 @@
     }
-    VStack(alignment: .leading, spacing: 8) {
-      HStack(spacing: 8) { Text("Socket").bold(); Callout(7) }
-      FormLayout {
-        FormRow("Part it holds:") { LineEdit("Rail · 2040") }
-        FormRow("Depth:") { LineEdit("10 mm") }
-        FormRow("Fit:") { ComboBox(items: ["Clearance", "Running", "Slip", "Press"], currentText: "Slip") }
-      }
+    FormLayout {
+      FormRow("Part it holds:") { ComboBox(items: ["None", "Pin · Rail"], currentText: "None"); Callout(7) }.id("E7")
     }
-    .padding(8).border(.separator).cornerRadius(3).id("E7")
     Spacer()
```
