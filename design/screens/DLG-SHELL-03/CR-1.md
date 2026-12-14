---
id: DLG-SHELL-03.CR-1
target: DLG-SHELL-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 94ad543bfb07
to: 108ca8928e7b
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,28 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "Settings", id: "DLG-SHELL-03", device: .fit, chrome: "windows", window: "dialog")
+
+HStack(alignment: .top, spacing: 16) {
+  VStack(alignment: .leading, spacing: 6) {
+    HStack(spacing: 6) { PageRow(name: "Appearance", current: true) }
+    HStack(spacing: 6) { PageRow(name: "Navigation").id("E2"); Callout(2) }
+    HStack(spacing: 6) { PageRow(name: "Learning").id("E3").ref("F-TYPE-4.AC3"); Callout(3) }
+    HStack(spacing: 6) { PageRow(name: "Files").id("E4"); Callout(4) }
+    HStack(spacing: 6) { PageRow(name: "Tester reports").id("E5"); Callout(5) }
+    HStack(spacing: 6) { PageRow(name: "Network").id("E6"); Callout(6) }
+    Spacer()
+  }
+  .padding(8).frame(width: 186, height: 250).background(.surface).border(.separator)
+  VStack(alignment: .leading, spacing: 14) {
+    HStack(spacing: 8) { Text("Appearance").font(.headline); Callout(1) }
+    FormLayout {
+      FormRow("Theme:") { HStack(spacing: 12) { RadioButton("System", checked: true); RadioButton("Light"); RadioButton("Dark"); RadioButton("High contrast") } }
+      FormRow("Interface scale:") { ComboBox(items: ["100 %", "125 %", "150 %", "175 %", "200 %"], currentText: "100 %").frame(width: 160) }
+      FormRow("Language:") { ComboBox(items: ["English"], currentText: "English").frame(width: 220) }
+    }
+    Spacer()
+  }
+  .frame(width: 440, height: 250).id("E1").ref("F-APP-5.AC5")
+}
+.padding(16).frame(width: 680)
```
