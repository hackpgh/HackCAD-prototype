---
id: SCR-PARAM-02.CR-1
target: SCR-PARAM-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 087208834809
to: 7e5b1995f868
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,44 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "Value field", id: "SCR-PARAM-02", device: .fit, chrome: "none")
+
+HBoxLayout(alignment: .top, spacing: 28) {
+  VStack(alignment: .leading, spacing: 10) {
+    Text("While a name is typed").foregroundStyle(.secondary)
+    Text("Fillet").bold()
+    HStack(spacing: 8) { Label("Radius:").frame(width: 60); LineEdit("=r_").state(.focused).frame(width: 190).id("E1"); Callout(1) }
+    HStack(alignment: .top, spacing: 8) {
+      Label("").frame(width: 60)
+      ListWidget {
+        ListWidgetItem("r_corner   12 mm").selected()
+        ListWidgetItem("r_grip   30 mm")
+        ListWidgetItem("r_bend   3 mm")
+      }
+      .frame(width: 190).id("E2")
+      Callout(2)
+    }
+  }
+  .frame(width: 300)
+  VStack(alignment: .leading, spacing: 10) {
+    Text("While a formula is typed").foregroundStyle(.secondary)
+    Text("Extrude").bold()
+    HStack(spacing: 8) { Label("Distance:").frame(width: 60); LineEdit("height - 20").state(.focused).frame(width: 190) }
+    HStack(spacing: 8) { Label("").frame(width: 60); Text("= 85 mm").bold().id("E3"); Callout(3) }
+  }
+  .frame(width: 300)
+  VStack(alignment: .leading, spacing: 10) {
+    Text("When the field is not being edited").foregroundStyle(.secondary)
+    Text("Fillet").bold()
+    HStack(spacing: 8) { Label("Radius:").frame(width: 60); PurpleField(text: "r_corner = 12 mm").id("E4"); Callout(4) }
+    HStack(alignment: .top, spacing: 8) {
+      Label("").frame(width: 60)
+      Popup(width: 190) {
+        HStack(spacing: 8) { Text("0.472 in").id("E5"); Callout(5) }
+        Text("r_corner: Sketch 1, Fillet 2")
+      }
+    }
+  }
+  .frame(width: 300)
+}
+.padding(16)
```
