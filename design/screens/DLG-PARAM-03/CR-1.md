---
id: DLG-PARAM-03.CR-1
target: DLG-PARAM-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: d89a0f5ca6de
to: 61bc9ac078d1
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,23 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Paste a parameter set", id: "DLG-PARAM-03", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 12) {
+  HStack(spacing: 8) { Text("Add 2 parameters from Gridfinity").bold().id("E1"); Callout(1) }
+  VStack(alignment: .leading, spacing: 8) {
+    HStack(spacing: 8) { Text("Name").bold().frame(width: 100, alignment: .leading); Text("Value").bold() }
+    Divider()
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 8) {
+        Text("grid").frame(width: 100, alignment: .leading); Text("42").frame(width: 50, alignment: .leading)
+        HStack(spacing: 10) { RadioButton("Keep mine", checked: true); RadioButton("Use theirs"); RadioButton("Add as a new name") }.id("E3"); Callout(3)
+      }
+      HStack(spacing: 8) { Text("height_unit").frame(width: 100, alignment: .leading); Text("7").frame(width: 50, alignment: .leading); Callout(2) }
+    }
+    .id("E2")
+  }
+  .padding(10).background(.surface).border(.separator)
+  HStack(spacing: 8) { Label("Group:"); LineEdit("Gridfinity").frame(width: 200).id("E4"); Callout(4) }
+  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Add", default: true) }.id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 600)
```
