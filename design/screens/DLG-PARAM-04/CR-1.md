---
id: DLG-PARAM-04.CR-1
target: DLG-PARAM-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: a84113982903
to: 5b142183f298
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,25 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Batch export", id: "DLG-PARAM-04", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 12) {
+  HStack(spacing: 8) { Label("Format:").frame(width: 60); HStack(spacing: 12) { RadioButton("3MF", checked: true); RadioButton("STL") }.id("E1"); Callout(1) }
+  HStack(spacing: 8) { Label("").frame(width: 60); HStack(spacing: 6) { PushButton("{units_x}"); PushButton("{units_y}"); PushButton("{units_h}"); PushButton("{dividers}"); PushButton("{magnets}") }.id("E2"); Callout(2) }
+  HStack(spacing: 8) { Label("Name:").frame(width: 60); LineEdit("bin-{units_x}x{units_y}x{units_h}").state(.focused).frame(width: 400).id("E3"); Callout(3) }
+  HStack(spacing: 8) { Label("").frame(width: 60); HStack(spacing: 8) { CheckBox("Include baseplate", checked: true); LineEdit("baseplate-{plate_x}x{plate_y}").frame(width: 260) }.id("E4"); Callout(4) }
+  HStack(alignment: .top, spacing: 8) {
+    Label("Files:").frame(width: 60)
+    ListWidget {
+      ListWidgetItem("bin-1x1x3.3mf")
+      ListWidgetItem("bin-2x1x3.3mf")
+      ListWidgetItem("bin-3x1x6.3mf")
+      ListWidgetItem("bin-3x2x6.3mf")
+      ListWidgetItem("baseplate-3x2.3mf")
+    }
+    .frame(width: 400).id("E5")
+    Callout(5)
+  }
+  HStack(spacing: 8) { Label("Folder:").frame(width: 60); HStack(spacing: 8) { LineEdit("Documents/HackCAD/prints").frame(width: 310); PushButton("Browse") }.id("E6"); Callout(6) }
+  HStack(spacing: 8) { Spacer(); PushButton("Export 5 files", default: true).id("E7"); Callout(7) }
+}
+.padding(16).frame(width: 600)
```
