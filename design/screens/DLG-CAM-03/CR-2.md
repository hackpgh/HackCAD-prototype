---
id: DLG-CAM-03.CR-2
target: DLG-CAM-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: b4ad5a7e542e
to: ea904fa48128
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,85 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "Post G-code", id: "DLG-CAM-03", device: .fit, chrome: "windows", window: "dialog")
+
+struct FileRow: View {
+  var name: String
+  var setup: String
+  var bits: String
+  var time: String
+  var selected: Bool = false
+  var body: some View {
+    HStack(spacing: 8) {
+      Text(name).bold().frame(width: 170, alignment: .leading)
+      Text(setup).frame(width: 64, alignment: .leading)
+      Text(bits).frame(maxWidth: .infinity, alignment: .leading)
+      Text(time)
+    }
+    .foregroundStyle(selected ? .white : .primary).padding(7).frame(maxWidth: .infinity).background(selected ? .blue : .surface)
+  }
+}
+struct ReasonRow: View {
+  var text: String
+  var button: String
+  var body: some View {
+    VStack(alignment: .leading, spacing: 6) {
+      RedLine(text: text)
+      PushButton(button)
+    }
+    .padding(8).frame(maxWidth: .infinity, alignment: .leading)
+  }
+}
+
+HStack(alignment: .top, spacing: 20) {
+  VStack(alignment: .leading, spacing: 12) {
+    HStack(spacing: 8) { Text("Shapeoko 3 XL · one file per setup, with a pause for each bit").bold().id("E1"); Callout(1) }
+    HStack(spacing: 6) { Text("Files"); Callout(2) }
+    VStack(spacing: 0) {
+      FileRow(name: "router-table-top_A.nc", setup: "Setup A", bits: "T3, T1, T5, T2", time: "31 min", selected: true)
+      FileRow(name: "router-table-top_B.nc", setup: "Setup B", bits: "T1", time: "18 min")
+    }
+    .frame(maxWidth: .infinity).border(.separator).id("E2").ref("F-CAM-5.AC1")
+    HStack(spacing: 6) { Text("router-table-top_A.nc starts with"); Callout(3) }
+    VStack(alignment: .leading, spacing: 4) {
+      Text("( HackCAD · router-table-top · Setup A of 2 )").font(.system(size: 12, design: .monospaced))
+      Text("( Stock 21 x 15 x 0.75 in MDF )").font(.system(size: 12, design: .monospaced))
+      Text("( Zero top, front-left corner )").font(.system(size: 12, design: .monospaced))
+      Text("( Units inches )").font(.system(size: 12, design: .monospaced))
+      Text("( Tools T3 1/8 flat · T1 1/4 flat · T5 90 V-bit · T2 60 V-bit )").font(.system(size: 12, design: .monospaced))
+      Text("( Flip on X after this file, on two pins )").font(.system(size: 12, design: .monospaced))
+    }
+    .padding(10).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).id("E3")
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 4) {
+        Toggle("Dry run", isOn: true)
+        Text("Runs the whole job in air, spindle off, 10 mm or more above the blank.")
+        Text("On because this is your first job on this machine").foregroundStyle(.secondary)
+      }
+      .frame(maxWidth: .infinity, alignment: .leading).id("E4").ref("F-CAM-5.AC3")
+      Callout(4)
+    }
+    HStack(spacing: 8) { CheckBox("The dry run went well").id("E8"); Callout(8) }
+    HStack(spacing: 8) {
+      HStack(spacing: 8) { Text("Folder"); LineEdit("Space CNC folder").frame(maxWidth: .infinity); PushButton("Change") }.frame(maxWidth: .infinity).id("E6")
+      Callout(6)
+    }
+    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Save files", default: true).id("E7"); Callout(7) }
+  }
+  .frame(width: 520)
+  Divider()
+  VStack(alignment: .leading, spacing: 12) {
+    StateCaption(text: "When posting is blocked, this takes the place of the files:")
+    HStack(spacing: 8) { Text("This job cannot be posted yet").bold(); Callout(5) }
+    VStack(alignment: .leading, spacing: 0) {
+      ReasonRow(text: "Gouge · 2 Pocket · Setup A · 1.0 mm too deep", button: "Go to the move")
+      Divider()
+      ReasonRow(text: "Uncut material · 7 Pocket · Setup B · 0.5 mm left", button: "Go to the move")
+      Divider()
+      ReasonRow(text: "Travel Z is missing", button: "Finish setup")
+    }
+    .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E5").ref("F-CAM-5.AC2")
+  }
+  .frame(width: 330)
+}
+.padding(16)
```
