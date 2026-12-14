---
id: DLG-HELP-02.CR-1
target: DLG-HELP-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: eb7a9cd4f10e
to: 2bb7c849a3fc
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
+import "hackcad/help"
+@Screen(title: "Settings", id: "DLG-HELP-02", device: .fit, chrome: "windows", window: "dialog")
+
+HStack(alignment: .top, spacing: 16) {
+  VStack(alignment: .leading, spacing: 6) {
+    PageRow(name: "Appearance"); PageRow(name: "Navigation"); PageRow(name: "Learning"); PageRow(name: "Files"); PageRow(name: "Tester reports", current: true); PageRow(name: "Network")
+    Spacer()
+  }
+  .padding(8).frame(width: 150, height: 270).background(.surface).border(.separator)
+  VStack(alignment: .leading, spacing: 12) {
+    Text("Tester reports").font(.headline)
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 5) {
+        Text("For testers: send problem reports straight to the developers. You need a GitHub token for the repository with Issues: read and write")
+        Link("How to make a token", destination: "#")
+      }
+      .id("E1")
+      Callout(1)
+    }
+    HStack(spacing: 8) { Label("Repository").frame(width: 72); LineEdit("hackpgh/HackCAD-prototype").frame(width: 300).id("E2"); Callout(2) }
+    HStack(spacing: 8) { Label("Token").frame(width: 72); LineEdit("", echoMode: .password).frame(width: 300).id("E3"); Callout(3) }
+    Text("A token is saved on this computer").foregroundStyle(.secondary).padding(.leading, 80)
+    HStack(spacing: 8) {
+      PushButton("Save token", default: true).id("E4").ref("F-APP-3.AC2"); Callout(4)
+      PushButton("Remove token").id("E5"); Callout(5)
+    }
+    Text("✓ Ready. Help ▸ Report a problem is now in the menu").foregroundStyle(.green)
+    Spacer()
+  }
+  .frame(width: 470, height: 270)
+}
+.padding(16).frame(width: 670)
```
