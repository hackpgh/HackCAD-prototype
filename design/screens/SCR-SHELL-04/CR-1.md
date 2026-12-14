---
id: SCR-SHELL-04.CR-1
target: SCR-SHELL-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 3af5dd39c9b5
to: d40f167e192f
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,27 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "Status bar", id: "SCR-SHELL-04", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 0) {
+  At(x: 372, y: 8) {
+    VStack(alignment: .leading, spacing: 8) {
+      MenuRow(name: "Millimetres", checked: true); MenuRow(name: "Inches (fractions)"); MenuRow(name: "Inches (decimals)")
+    }
+    .padding(10).frame(width: 190).background(.surface).border(.separator)
+  }
+  StatusBar {
+    HStack(spacing: 8) { Label("Unsaved changes · recovery copy 14:32").id("E1").ref("F-APP-2.AC4"); Callout(1) }.frame(width: 350, alignment: .leading)
+    Separator()
+    HStack(spacing: 8) { Label("mm · 0.01 ▾").id("E2").ref("F-APP-1.AC2"); Callout(2) }.frame(width: 200, alignment: .leading)
+    Separator()
+    HStack(spacing: 8) { Label("1 face · 1,600 mm²").id("E3"); Callout(3) }.frame(width: 230, alignment: .leading)
+    Separator()
+    HStack(spacing: 8) { Label("2 things free: height, position").id("E4"); Callout(4) }
+    Spacer()
+    Separator()
+    HStack(spacing: 8) { Label("Prusa MK4 · fits").id("E5"); Callout(5) }
+  }
+  .frame(maxWidth: .infinity)
+}
+.frame(width: 1330)
```
