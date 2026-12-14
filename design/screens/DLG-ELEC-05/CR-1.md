---
id: DLG-ELEC-05.CR-1
target: DLG-ELEC-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 6a87ec82caf1
to: c1e0991a0fcf
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,60 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "Export config", id: "DLG-ELEC-05", device: .fit, chrome: "none")
+
+struct CfgLine: View {
+  var key: String
+  var value: String = ""
+  var model: Bool = false
+  var body: some View {
+    HStack(spacing: 6) {
+      Text(key).font(.system(size: 11, design: .monospaced))
+      if value != "" {
+        if model { Text(value).font(.system(size: 11, design: .monospaced)).bold().foregroundStyle(.blue).underline() } else { Text(value).font(.system(size: 11, design: .monospaced)) }
+      }
+      Spacer()
+    }
+  }
+}
+
+VStack(alignment: .leading, spacing: 18) {
+  Framed(title: "Export config", width: 880) {
+    VBoxLayout(spacing: 12) {
+      HBoxLayout(spacing: 8) { Label("Firmware:"); HBoxLayout(spacing: 12) { RadioButton("FluidNC", checked: true); RadioButton("Marlin"); RadioButton("Custom script") }.id("E1"); Callout(1); Spacer() }
+      HBoxLayout(spacing: 8) { Label("Axes").bold(); Callout(2); Spacer() }
+      TableView(columns: ["Axis", "Steps", "From", "Travel limits", "From", "Pins", "From"], rows: [
+        ["Slide", "80 per mm", "belt 20T, 1/16 steps", "0 to 500 mm", "parameter travel", "26, 25", "pin map"],
+        ["Pan", "26.67 per °", "gear 3:1, 1/16 steps", "−45° to 45°", "joint limits", "27, 14", "pin map"]
+      ], rowHeaders: false).id("E2")
+      HBoxLayout(spacing: 8) { Label("Preview · config.yaml").bold(); Callout(4); Spacer(); Text("Highlighted").bold().foregroundStyle(.blue).underline(); Text("= from the model").foregroundStyle(.secondary) }
+      ScrollView {
+        VStack(alignment: .leading, spacing: 3) {
+          CfgLine(key: "name:", value: "camera-slider", model: true)
+          CfgLine(key: "axes:")
+          CfgLine(key: "  x:")
+          CfgLine(key: "    steps_per_mm:", value: "80.000", model: true)
+          CfgLine(key: "    max_travel_mm:", value: "500.000", model: true)
+          CfgLine(key: "    motor0:")
+          CfgLine(key: "      limit_neg_pin:", value: "gpio.34", model: true)
+          CfgLine(key: "      step_pin:", value: "gpio.26", model: true)
+          CfgLine(key: "      direction_pin:", value: "gpio.25", model: true)
+          CfgLine(key: "  a:")
+          CfgLine(key: "    steps_per_mm:", value: "26.667", model: true)
+          CfgLine(key: "    max_travel_mm:", value: "90.000", model: true)
+          CfgLine(key: "    motor0:")
+          CfgLine(key: "      step_pin:", value: "gpio.27", model: true)
+          CfgLine(key: "      direction_pin:", value: "gpio.14", model: true)
+        }
+        .padding(10)
+      }
+      .frame(height: 290).background(.surface).border(.separator).id("E4")
+      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Save", default: true).id("E5"); Callout(5) }
+    }
+    .padding(16).frame(maxWidth: .infinity)
+  }
+  OtherState(when: "When Custom script is picked", width: 520) {
+    HBoxLayout(spacing: 8) { Label("Script template:"); HBoxLayout(spacing: 6) { LineEdit("slider-moves.tmpl"); PushButton("Browse…") }.id("E3"); Callout(3) }
+  }
+}
+.padding(6)
```
