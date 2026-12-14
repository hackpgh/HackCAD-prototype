---
id: DLG-SHELL-02.CR-1
target: DLG-SHELL-02
kind: revision
version: 0.3.1
date: 2026-12-14
summary: Mockup added
pins: [definition@0.3.0]
from: b2d66bd7b53b
to: 7e235081268d
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,20 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Restore your work", id: "DLG-SHELL-02", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(spacing: 14) {
+  HStack(alignment: .top, spacing: 14) {
+    Image("shared/part-shelf.svg").resizable().frame(width: 84, height: 54)
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { Text("HackCAD closed unexpectedly. Your work on bookshelf was kept").bold().id("E1").ref("F-APP-2.AC2"); Callout(1) }
+      HStack(spacing: 8) { Text("Last change 14:32 · 7 changes since you last saved").foregroundStyle(.secondary).id("E2"); Callout(2) }
+    }
+  }
+  HStack(spacing: 8) {
+    Link("Decide later", destination: "#").id("E5"); Callout(5)
+    Spacer()
+    PushButton("Open last saved version").id("E4"); Callout(4)
+    PushButton("Restore", default: true).state(.focused).id("E3").ref("F-APP-2.AC3"); Callout(3)
+  }
+}
+.padding(16).frame(width: 580)
```
