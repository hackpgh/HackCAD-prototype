---
id: DLG-PARAM-01.CR-1
target: DLG-PARAM-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 3ebb4ce513ac
to: c54a866293b9
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,34 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "New parameter", id: "DLG-PARAM-01", device: .fit, chrome: "none")
+
+HBoxLayout(alignment: .top, spacing: 28) {
+  VStack(alignment: .leading, spacing: 10) {
+    Text("A new name typed in a value field").foregroundStyle(.secondary)
+    HStack(spacing: 8) { Label("Radius:").frame(width: 60); LineEdit("=r_side").frame(width: 230) }
+    HStack(spacing: 8) {
+      Label("").frame(width: 60)
+      Popup(width: 310, edge: .blue) {
+        HStack(spacing: 8) { Text("r_side is new. Value?").bold().id("E1"); Callout(1) }
+        HStack(spacing: 8) { Label("Value:").frame(width: 46); LineEdit("6 mm").state(.focused).frame(width: 150).id("E2"); Callout(2) }
+        HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Create", default: true) }.id("E4"); Callout(4) }
+      }
+    }
+  }
+  .frame(width: 400)
+  VStack(alignment: .leading, spacing: 10) {
+    Text("Make parameter, on a size that has a label").foregroundStyle(.secondary)
+    HStack(spacing: 8) { Label("Corner radius:").frame(width: 84); LineEdit("6 mm").frame(width: 206) }
+    HStack(spacing: 8) {
+      Label("").frame(width: 84)
+      Popup(width: 310, edge: .blue) {
+        HStack(spacing: 8) { Label("Name:").frame(width: 46); LineEdit("corner_radius").state(.focused).frame(width: 150).id("E3"); Callout(3) }
+        HStack(spacing: 8) { Label("Value:").frame(width: 46); LineEdit("6 mm").frame(width: 150) }
+        HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Create", default: true) }
+      }
+    }
+  }
+  .frame(width: 410)
+}
+.padding(16)
```
