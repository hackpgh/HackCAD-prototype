---
id: DLG-PARAM-02.CR-1
target: DLG-PARAM-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 6d20ab41fd0a
to: 10121c0cda40
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,14 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Delete a parameter in use", id: "DLG-PARAM-02", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 14) {
+  HStack(spacing: 8) { Text("wall is used in 10 places. What should replace it?").bold().id("E1"); Callout(1) }
+  VStack(alignment: .leading, spacing: 10) {
+    HStack(spacing: 8) { HStack(spacing: 8) { RadioButton("Its value now", checked: true).state(.focused); Text("2 mm, as a plain number").foregroundStyle(.secondary) }.id("E2"); Callout(2) }
+    HStack(spacing: 8) { HStack(spacing: 8) { RadioButton("Another parameter"); ComboBox(items: ["fit_slip   0.2 mm", "lid_h   12 mm"], currentText: "").frame(width: 180) }.id("E3"); Callout(3) }
+  }
+  HStack(spacing: 8) { Text("▸ Places (10)").id("E4"); Callout(4) }
+  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Replace and delete", default: true) }.id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 480)
```
