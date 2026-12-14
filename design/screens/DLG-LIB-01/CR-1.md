---
id: DLG-LIB-01.CR-1
target: DLG-LIB-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 93e61f9e793c
to: 2ebb7e3e6eae
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/bin.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 280 170" width="280" height="170" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="280" height="170" fill="#f1f3f5"/><path d="M126.0 48.5L205.7 94.5L167.8 116.4L88.2 70.4z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M126.0 48.5L88.2 70.4L88.2 47.4L126.0 25.6z" fill="#aecff2" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M126.0 48.5L205.7 94.5L205.7 71.5L126.0 25.6z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M166.8 72.1L129.0 94.0L129.0 74.4L166.8 52.6z" fill="#aecff2" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M164.8 51.4L166.8 52.6L129.0 74.4L127.0 73.3z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M209.7 96.8L167.8 121.0L167.8 95.7L209.7 71.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M84.2 72.7L167.8 121.0L167.8 95.7L84.2 47.4z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M204.7 100.9L168.8 121.6L168.8 120.4L208.7 97.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M89.2 76.7L125.0 97.4L125.0 96.3L85.2 73.3z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M131.0 100.9L166.8 121.6L166.8 120.4L127.0 97.4z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M126.0 23.3L209.7 71.5L167.8 95.7L84.2 47.4zM126.0 25.6L88.2 47.4L167.8 93.4L205.7 71.5z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.4" fill-rule="evenodd"/><circle cx="147" cy="82" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="2.4"/><circle cx="168" cy="124" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="2.4"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,87 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Publish as template", id: "DLG-LIB-01", device: .fit, chrome: "windows", window: "dialog")
+
+struct Setting: View {
+  var name: String
+  var label: String
+  var low: String = ""
+  var high: String = ""
+  var body: some View {
+    HStack(spacing: 8) {
+      CheckBox(name, checked: true).frame(width: 90)
+      LineEdit(label).frame(width: 150)
+      LineEdit(low).frame(width: 64)
+      LineEdit(high).frame(width: 64)
+    }
+  }
+}
+struct LockedSetting: View {
+  var name: String
+  var body: some View { HStack(spacing: 8) { CheckBox(name).frame(width: 90); Image(systemName: "lock").font(.caption) } }
+}
+struct SizeRow: View {
+  var cells: [String]
+  var body: some View {
+    HStack(spacing: 8) {
+      ForEach(cells) { c in LineEdit(c).frame(width: 66) }
+      Text("✓").bold().foregroundStyle(.green)
+    }
+  }
+}
+
+VBoxLayout(alignment: .leading, spacing: 12) {
+  HStack(alignment: .top, spacing: 24) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 8) { Label("Library:").frame(width: 50); HStack(spacing: 12) { RadioButton("My library"); RadioButton("HackPGH shared library", checked: true) }.id("E2"); Callout(2) }
+      HStack(spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 8) { Label("Name:").frame(width: 50); LineEdit("Gridfinity bin").frame(width: 300) }
+          HStack(spacing: 8) { Label("Shelf:").frame(width: 50); ComboBox(items: ["Hardware", "Printer parts", "Storage"], currentText: "Storage").frame(width: 300) }
+          HStack(spacing: 8) { Label("Tags:").frame(width: 50); LineEdit("gridfinity, bin, drawer").frame(width: 300) }
+        }
+        .id("E1")
+        Callout(1)
+      }
+      Separator()
+      HStack(spacing: 8) { Text("Settings others can change").bold(); Callout(3) }
+      VStack(alignment: .leading, spacing: 6) {
+        HStack(spacing: 8) {
+          Text("Parameter").foregroundStyle(.secondary).frame(width: 90, alignment: .leading); Text("Label").foregroundStyle(.secondary).frame(width: 150, alignment: .leading)
+          Text("Smallest").foregroundStyle(.secondary).frame(width: 64, alignment: .leading); Text("Largest").foregroundStyle(.secondary).frame(width: 64, alignment: .leading)
+        }
+        Setting(name: "units_x", label: "Cells wide", low: "1", high: "6")
+        Setting(name: "units_y", label: "Cells deep", low: "1", high: "4")
+        Setting(name: "units_h", label: "Height units", low: "2", high: "12")
+        Setting(name: "dividers", label: "Dividers", low: "0", high: "5")
+        HStack(spacing: 8) { CheckBox("magnets", checked: true).frame(width: 90); LineEdit("Magnets").frame(width: 150) }
+        LockedSetting(name: "grid"); LockedSetting(name: "unit_h"); LockedSetting(name: "wall")
+      }
+      .id("E3")
+    }
+    .frame(width: 440)
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(alignment: .bottom, spacing: 10) { HStack(alignment: .bottom, spacing: 10) { Image("DLG-LIB-01/bin.svg").resizable().frame(width: 280, height: 170).border(.separator); PushButton("Take again") }.id("E8"); Callout(8) }
+      HStack(spacing: 8) { Text("Snap points").bold(); Callout(5) }
+      VStack(alignment: .leading, spacing: 4) {
+        ListWidget { ListWidgetItem("foot centre"); ListWidgetItem("base corner").selected() }.frame(width: 280)
+        Text("Click a hole, axis or face to add one").font(.caption).foregroundStyle(.secondary)
+      }
+      .id("E5")
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("Cuts into its host:").frame(width: 110); ComboBox(items: ["None", "Magnet holes"], currentText: "None").frame(width: 162) }.id("E6"); Callout(6) }
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("Dimension source:").frame(width: 110); LineEdit("Measured by me").frame(width: 162) }.id("E7"); Callout(7) }
+    }
+    .frame(width: 420)
+  }
+  Separator()
+  HStack(spacing: 8) { Text("Sizes").bold(); Callout(4) }
+  VStack(alignment: .leading, spacing: 6) {
+    HStack(spacing: 8) { ForEach(["Name", "units_x", "units_y", "units_h", "dividers", "magnets"]) { c in Text(c).foregroundStyle(.secondary).frame(width: 66, alignment: .leading) } }
+    SizeRow(cells: ["Screws", "1", "1", "3", "0", "Yes"])
+    SizeRow(cells: ["Bits", "2", "1", "3", "1", "Yes"])
+    SizeRow(cells: ["Drivers", "3", "1", "6", "0", "Yes"])
+  }
+  .id("E4")
+  HStack(spacing: 8) { Spacer(); PushButton("Send for approval", default: true).id("E9"); Callout(9) }
+}
+.padding(16).frame(width: 920)
```
