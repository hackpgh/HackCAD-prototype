---
id: SCR-LIB-02.CR-5
target: SCR-LIB-02
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: cea8bca256f6
to: 5724591ce635
---

## Clauses

@ meta.satisfies
- [F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC4, F-LIB-2.AC5, F-LIB-2.AC6, F-LIB-2.AC7]
+ [F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC4, F-LIB-2.AC5, F-LIB-2.AC6, F-LIB-2.AC7, F-LIB-2.AC8]
@ E5 edit
~ Ghost cut | Footprint only | red-tinted ghost of the material that will be removed, seen through the [-host;-]{+host, with the gap of each hole's fit and without a hole that is there already;+} it follows the drag, and stays after the drop until Enter or Esc.
@ E7 edit
~ Holes in | list of hosts | Footprint only; the touched body is ticked.{+ Not built yet: the holes go into the body the part was dropped on.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,5 +22,23 @@
   Label("Library")
-  LineEdit("nema 17")
-  LibCard(picture: "SCR-LIB-02/motor.svg", name: "NEMA 17 stepper", size: "Body length 40 mm", selected: true)
-  LibCard(picture: "SCR-LIB-02/motor.svg", name: "NEMA 17 pancake", size: "42.3 mm square, short body")
+  VStack(alignment: .leading, spacing: 4) {
+    HStack(spacing: 6) { PushButton("Back to the parts") }
+    Text("NEMA 17 stepper").bold()
+    HStack(spacing: 4) { HStack(spacing: 4) { Label("Size:").frame(width: 60); ComboBox(items: ["Body length 34 mm", "Body length 40 mm"], currentText: "Body length 40 mm").frame(width: 145) }.id("E1"); Callout(1) }
+    HStack(spacing: 4) {
+      VStack(alignment: .leading, spacing: 4) {
+        HStack(spacing: 4) { Label("Shaft length:").frame(width: 76); LineEdit("24 mm").frame(width: 129) }
+        HStack(spacing: 4) { Label("Width:").frame(width: 76); Image(systemName: "lock").font(.caption); Text("42.3 mm").foregroundStyle(.secondary) }
+      }
+      .id("E2")
+      Callout(2)
+    }
+    HStack(spacing: 4) { Label("Insert as"); Callout(3) }
+    VStack(alignment: .leading, spacing: 4) {
+      SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 236)
+      Text("Footprint: cuts its holes into the part").font(.caption).foregroundStyle(.secondary)
+      Text("it sits on · in the parts list, not exported").font(.caption).foregroundStyle(.secondary)
+      PushButton("Insert")
+    }
+    .id("E3")
+  }
 } viewport: {
@@ -36,26 +54,8 @@
   VBoxLayout(alignment: .leading, spacing: 10) {
-    Text("NEMA 17 stepper").bold()
-    HStack(spacing: 6) { HStack(spacing: 6) { Label("Size:").frame(width: 64); ComboBox(items: ["Body length 34 mm", "Body length 40 mm", "Body length 48 mm"], currentText: "Body length 40 mm").frame(width: 152) }.id("E1"); Callout(1) }
-    HStack(spacing: 6) {
-      VStack(alignment: .leading, spacing: 8) {
-        HStack(spacing: 6) { Label("Shaft length:").frame(width: 76); LineEdit("24 mm").frame(width: 140) }
-        HStack(spacing: 6) { Label("Width:").frame(width: 76); Image(systemName: "lock").font(.caption); Text("42.3 mm").foregroundStyle(.secondary) }
-      }
-      .id("E2")
-      Callout(2)
-    }
+    Text("The menu of the part's row or chip").font(.caption).foregroundStyle(.secondary)
+    HStack(spacing: 6) { Toggle("Travel envelope", isOn: true).id("E9"); Callout(9) }
     Separator()
-    HStack(spacing: 6) { Text("Insert as"); Callout(3) }
-    VStack(alignment: .leading, spacing: 6) {
-      SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 246)
-      Text("Footprint: cuts its holes into the part it sits on").font(.caption).foregroundStyle(.secondary)
-    }
-    .id("E3")
-    Separator()
-    HStack(spacing: 6) { Toggle("Show travel envelope (machine references)", isOn: false).id("E9"); Callout(9) }
-    Separator()
-    HStack(spacing: 6) { Text("Holes in"); Callout(7) }
+    HStack(spacing: 6) { Text("Holes in (not built yet)"); Callout(7) }
     VStack(alignment: .leading, spacing: 6) { CheckBox("Far end plate", checked: true); CheckBox("Carriage"); CheckBox("2040 V-slot rail") }.id("E7")
     Spacer()
-    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
   }
```
