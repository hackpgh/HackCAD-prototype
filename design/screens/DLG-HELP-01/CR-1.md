---
id: DLG-HELP-01.CR-1
target: DLG-HELP-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 2a9a811da1c4
to: 5e2c3de054de
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,29 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Report a problem", id: "DLG-HELP-01", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 10) {
+  HStack(spacing: 8) { Label("Title"); Callout(1) }
+  LineEdit("Fillet fails on the lip of the phone stand").state(.focused).id("E1")
+  HStack(spacing: 8) { Label("What happened?"); Callout(2) }
+  PlainTextEdit(plainText: "I picked the short edge at the front of the lip and typed 2 mm.\nI expected a round edge. The fillet turned red and the edge stayed sharp.", rows: 4).id("E2")
+  HStack(spacing: 8) { Label("This will be posted"); Callout(3) }
+  VStack(alignment: .leading, spacing: 5) {
+    Text("Fillet fails on the lip of the phone stand").bold()
+    Text("I picked the short edge at the front of the lip and typed 2 mm. I expected a round edge. The fillet turned red and the edge stayed sharp.")
+    Separator()
+    Text("Version and build: HackCAD 0.1.0, build 214")
+    Text("System: Windows 11, 64-bit")
+    Text("Graphics card and driver: integrated graphics, driver 31.0.101")
+    Text("Workspace: Model")
+    Text("Label: tester-report")
+    Text("Repository: hackpgh/HackCAD-prototype")
+  }
+  .padding(10).frame(maxWidth: .infinity, alignment: .leading).border(.separator).id("E3").ref("F-APP-3.AC1")
+  HStack(spacing: 8) {
+    Spacer()
+    PushButton("Cancel").id("E5"); Callout(5)
+    PushButton("Send report", default: true).id("E4").ref("F-APP-3.AC3"); Callout(4)
+  }
+}
+.padding(16).frame(width: 600)
```
