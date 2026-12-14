---
id: DLG-SHELL-01.CR-1
target: DLG-SHELL-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 7cdd0b892b18
to: d634772d0309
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
+@Screen(title: "Project type and tool sets", id: "DLG-SHELL-01", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 12) {
+  HStack(spacing: 8) { Text("Project type").font(.headline); Callout(1) }
+  HStack(spacing: 10) {
+    SmallType(picture: "shared/type-wood.svg", name: "Woodworking")
+    SmallType(picture: "shared/type-print.svg", name: "3D print", selected: true)
+    SmallType(picture: "shared/type-elec.svg", name: "Electronics")
+    SmallType(picture: "shared/type-metal.svg", name: "Machining")
+  }
+  .id("E1").ref("F-TYPE-1.AC3")
+  HStack(spacing: 8) { Text("Tool sets").font(.headline); Callout(2) }
+  VStack(spacing: 0) {
+    SetRow(name: "3D print", adds: "printers, plates, print checks", on: true, locked: "Part of 3D print")
+    Separator()
+    SetRow(name: "Motion", adds: "linkages, drives, motion studies", on: true)
+    Separator()
+    SetRow(name: "Electronics", adds: "modules, wiring, enclosures", on: true)
+    Separator()
+    SetRow(name: "CNC toolpaths", adds: "the CAM tools, tool library, machine profiles")
+    Separator()
+    SetRow(name: "Casting", adds: "patterns, shrink, draft and core checks")
+  }
+  .frame(width: 734).background(.surface).border(.separator).id("E2").ref("F-TYPE-1.AC5")
+  HStack(spacing: 8) {
+    Text("Your model and units stay as they are").id("E3"); Callout(3)
+    Spacer()
+    Callout(4); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Apply", default: true) }.id("E4")
+  }
+}
+.padding(16).frame(width: 766)
```
