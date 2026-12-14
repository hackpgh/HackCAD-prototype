---
id: DLG-ELEC-02.CR-1
target: DLG-ELEC-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 8d434ce9d010
to: f122f12af012
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,47 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "Promote", id: "DLG-ELEC-02", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 18) {
+  Framed(title: "Promote", width: 560) {
+    VBoxLayout(spacing: 12) {
+      FormLayout {
+        FormRow("Board size:") { ComboBox(items: ["Fit to parts", "70 × 50 mm", "100 × 70 mm"], currentText: "Fit to parts").state(.focused).id("E1"); Callout(1) }
+        FormRow("Copper sides:") { HBoxLayout(spacing: 12) { RadioButton("Single-sided", checked: true); RadioButton("Double-sided") }.id("E2"); Callout(2) }
+        FormRow("Machine and bit:") {
+          VBoxLayout(spacing: 5) {
+            ComboBox(items: ["Shapeoko 3 XL"], currentText: "Shapeoko 3 XL")
+            ComboBox(items: ["30° V-bit, 0.1 mm tip"], currentText: "30° V-bit, 0.1 mm tip")
+            Text("Traces 0.6 mm, gaps 0.4 mm").foregroundStyle(.secondary)
+          }
+          .id("E3")
+          Callout(3)
+        }
+        FormRow("Parts side:") { VBoxLayout(spacing: 6) { RadioButton("Bare side (solder on the copper side)", checked: true); RadioButton("Copper side") }.id("E4"); Callout(4) }
+        FormRow("Priority:") { HBoxLayout(spacing: 12) { RadioButton("Fewest jumpers", checked: true); RadioButton("Smallest board") }.id("E5"); Callout(5) }
+        FormRow("Rail names:") {
+          VBoxLayout(spacing: 5) {
+            HBoxLayout(spacing: 6) { Label("Rail + (bottom):").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "5V", editable: true) }
+            HBoxLayout(spacing: 6) { Label("Rail − (bottom):").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "GND", editable: true) }
+          }
+          .id("E6")
+          Callout(6)
+        }
+      }
+      VStack(alignment: .leading, spacing: 6) {
+        Text("ⓘ  2 parts are not on the breadboard: C1, C2. They will be added beside the others.")
+        Text("ⓘ  3 connections are not wired yet. The board will include them.")
+      }
+      .padding(9).frame(maxWidth: .infinity, alignment: .leading).border(.separator).cornerRadius(4)
+      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Promote", default: true).id("E7"); Callout(7) }
+    }
+    .padding(16).frame(maxWidth: .infinity)
+  }
+  OtherState(when: "When Perfboard was chosen, this replaces Board size to Priority", width: 560) {
+    FormLayout {
+      FormRow("Perfboard size:") { HBoxLayout(spacing: 8) { ComboBox(items: ["Fit to parts", "Columns × rows"], currentText: "Fit to parts"); SpinBox(value: 24).disabled(); Label("×"); SpinBox(value: 18).disabled() }.id("E8"); Callout(8) }
+    }
+  }
+}
+.padding(6)
```
