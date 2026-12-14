---
id: SCR-WOOD-08.CR-1
target: SCR-WOOD-08
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 26b8007d963e
to: f40da058b841
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,101 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "bookshelf — HackCAD", id: "SCR-WOOD-08", device: .fit, chrome: "windows")
+
+VStack(alignment: .leading, spacing: 0) {
+  AppWindow(selected: "Rail × 2", hint: "Click a row to select its part in the view") tools: {
+    WoodTools(active: "Cut list")
+  } left: {
+    Label("Model tree")
+    TabWidget(selection: "Parts") {
+      Tab("Parts") {
+        TreeWidget {
+          TreeWidgetItem("Side panel L") { WoodChip(process: "cut") }
+          TreeWidgetItem("Side panel R") { WoodChip(process: "cut") }
+          TreeWidgetItem("Top") { WoodChip(process: "cut") }
+          TreeWidgetItem("Bottom") { WoodChip(process: "cut") }
+          TreeWidgetItem("Shelf × 4") { WoodChip(process: "cut") }
+          TreeWidgetItem("Back panel") { WoodChip(process: "cut") }
+          TreeWidgetItem("Stile × 2") { WoodChip(process: "cut") }
+          TreeWidgetItem("Rail × 2") { WoodChip(process: "cut", on: true) }.selected()
+        }
+      }
+      Tab("Sketches") { Label("") }
+    }
+    .frame(maxHeight: .infinity)
+    LibraryShelves()
+  } viewport: {
+    VStack(spacing: 0) {
+      Image("SCR-WOOD-08/model.svg").resizable().frame(width: 904, height: 384)
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) {
+          TabBar(items: ["Cut list", "Lumber order", "Sheet layout"], selection: "Cut list"); Callout(1)
+          Spacer()
+          Toggle("Rough sizes", isOn: false).id("E3"); Callout(3)
+          Spacer()
+          HStack(spacing: 6) { PushButton("Save CSV"); PushButton("Print") }.id("E8"); Callout(8)
+        }
+        Table {
+          TableRow { Text("Part").bold(); Text("Qty").bold(); Text("Thickness").bold(); Text("Width").bold(); Text("Length").bold(); Text("Grain").bold(); HStack(spacing: 6) { Text("Notes").bold(); Callout(2) } }
+          TableRow { Text("Plywood, 3/4 in (birch)").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
+          TableRow { Text("Side panel"); Text("2"); Text("23/32"); Text("11 1/4"); Text("60"); Text("along the 60 in side"); Text("") }
+          TableRow { Text("Top, bottom"); Text("2"); Text("23/32"); Text("11 1/4"); Text("35"); Text("along the 35 in side"); Text("") }
+          TableRow { Text("Shelf"); Text("4"); Text("23/32"); Text("11 1/4"); Text("35"); Text("along the 35 in side"); Text("") }
+          TableRow { Text("Plywood, 1/4 in").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
+          TableRow { Text("Back panel"); Text("1"); Text("7/32"); Text("35 1/2"); Text("59 1/2"); Text("along the 59 1/2 in side"); Text("") }
+          TableRow { Text("Maple 4/4").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
+          TableRow { Text("Stile"); Text("2"); Text("3/4"); Text("1 1/2"); Text("60"); Text("along the 60 in side"); Text("") }
+          TableRow { Text("▸ Rail").bold(); Text("2").bold(); Text("3/4").bold(); Text("1 1/2").bold(); Text("35").bold(); Text("along the 35 in side").bold(); Text("+1 in tenon, 2 ends").bold().id("E2") }
+        }
+        .frame(maxWidth: .infinity).id("E1")
+      }
+      .padding(8).frame(width: 904, height: 298)
+    }
+  } right: {
+    Label("Properties")
+    VBoxLayout(spacing: 10) {
+      Text("Rail").font(.headline)
+      FormLayout {
+        FormRow("Stock:") { ComboBox(items: ["Maple 4/4"], currentText: "Maple 4/4") }
+        FormRow("Length:") { LineEdit("35 in") }
+        FormRow("Width:") { LineEdit("1 1/2 in") }
+      }
+      Spacer()
+    }
+    .padding(6).frame(maxHeight: .infinity)
+  } history: {
+    Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1"); Step(label: "Face frame"); Step(label: "Joinery"); RollbackBar()
+  }
+  .frame(width: 1440, height: 868)
+  Separator()
+  HStack(alignment: .top, spacing: 16) {
+    VStack(alignment: .leading, spacing: 10) {
+      Text("The same panel with its second tab").foregroundStyle(.secondary)
+      TabBar(items: ["Cut list", "Lumber order", "Sheet layout"], selection: "Lumber order")
+      HStack(spacing: 8) { Text("Lumber order").font(.headline); Callout(4) }
+      VStack(alignment: .leading, spacing: 10) {
+        HStack(spacing: 8) { Label("Waste"); ComboBox(items: ["FAS · 20 %", "#1 common · 30 %"], currentText: "FAS · 20 %").frame(width: 170) }
+        TableWidget(columns: ["Stock", "To buy", "Parts"],
+                    rows: [["Maple 4/4", "3.2 board feet", "4"], ["Plywood, 3/4 in (birch)", "1 sheet, 48 × 96", "8"], ["Plywood, 1/4 in", "1 sheet, 48 × 96", "1"]])
+      }
+      .id("E4")
+    }
+    .frame(width: 560)
+    VStack(alignment: .leading, spacing: 10) {
+      Text("The same panel with its third tab").foregroundStyle(.secondary)
+      HStack(spacing: 10) {
+        TabBar(items: ["Cut list", "Lumber order", "Sheet layout"], selection: "Sheet layout")
+        Spacer()
+        HStack(spacing: 8) { Label("Kerf"); LineEdit("1/8 in").frame(width: 70); CheckBox("Keep grain direction", checked: true) }.id("E6"); Callout(6)
+        Spacer()
+        PushButton("Optimise", default: true).id("E7"); Callout(7)
+      }
+      HStack(spacing: 8) { Text("Plywood, 3/4 in (birch) · sheet 1 of 1 · 81 % used").bold(); Callout(5) }
+      Image("SCR-WOOD-08/sheet.svg").resizable().frame(width: 696, height: 354).id("E5")
+    }
+    .frame(maxWidth: .infinity)
+  }
+  .padding(16)
+}
+.frame(width: 1440)
--- /dev/null
+++ b/model.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 384" width="904" height="384" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="384" fill="#f7f8fa"/><path d="M360.6 260.4L471.6 324.4L471.6 108.4L360.6 44.4z" fill="#eceae4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M360 44L362.8 45.6L327.7 65.9L324.9 64.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M324.9 280.2L327.7 281.9L327.7 65.9L324.9 64.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 261.6L327.7 281.9L327.7 65.9L362.8 45.6z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 249.4L469.1 310.8L434 331L327.7 269.6z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.7 272.9L434 334.2L434 331L327.7 269.6z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 314L434 334.2L434 331L469.1 310.8z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 208L469.1 269.4L434 289.6L327.7 228.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.7 231.5L434 292.9L434 289.6L327.7 228.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 272.6L434 292.9L434 289.6L469.1 269.4z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 166.6L469.1 228L434 248.2L327.7 186.8z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.7 190.1L434 251.4L434 248.2L327.7 186.8z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 231.2L434 251.4L434 248.2L469.1 228z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 125.2L469.1 186.6L434 206.8L327.7 145.4z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.7 148.7L434 210L434 206.8L327.7 145.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 189.8L434 210L434 206.8L469.1 186.6z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 83.8L469.1 145.2L434 165.4L327.7 104z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.7 107.3L434 168.7L434 165.4L327.7 104z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 148.4L434 168.7L434 165.4L469.1 145.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M362.8 45.6L469.1 107L434 127.2L327.7 65.9z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.7 69.1L434 130.5L434 127.2L327.7 65.9z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 110.2L434 130.5L434 127.2L469.1 107z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M469.1 107L471.9 108.6L436.8 128.9L434 127.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M434 343.2L436.8 344.9L436.8 128.9L434 127.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M471.9 324.6L436.8 344.9L436.8 128.9L471.9 108.6z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M322.6 281.6L327.3 284.3L327.3 68.3L322.6 65.6z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M429.8 343.5L434.5 346.2L434.5 130.2L429.8 127.5z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.3 277.1L429.8 336.3L429.8 330.9L327.3 271.7z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6"/><path d="M327.3 73.7L429.8 132.9L429.8 127.5L327.3 68.3z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/sheet.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 696 354" width="696" height="354" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="696" height="354" fill="#f7f8fa"/><rect x="26" y="26" width="633.6" height="316.8" fill="#f5ecd8" stroke="#6b7278" stroke-width="1.3"/><rect x="26" y="26" width="396" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M32.6 39.2h382.8"/><path d="M32.6 52.4h382.8"/><path d="M32.6 76.2h382.8"/><path d="M32.6 88h382.8"/></g><rect x="128.3" y="52" width="191.4" height="21" rx="3" fill="#fff" /><text x="224" y="67" text-anchor="middle" fill="#222" >Side panel L · 60 × 11 1/4</text><rect x="422.8" y="26" width="231" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M429.4 39.2h217.8"/><path d="M429.4 52.4h217.8"/><path d="M429.4 76.2h217.8"/><path d="M429.4 88h217.8"/></g><rect x="473.7" y="52" width="129.3" height="21" rx="3" fill="#fff" /><text x="538.3" y="67" text-anchor="middle" fill="#222" >Top · 35 × 11 1/4</text><rect x="26" y="101.1" width="396" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M32.6 114.3h382.8"/><path d="M32.6 127.5h382.8"/><path d="M32.6 151.2h382.8"/><path d="M32.6 163.1h382.8"/></g><rect x="128.3" y="127" width="191.4" height="21" rx="3" fill="#fff" /><text x="224" y="142" text-anchor="middle" fill="#222" >Side panel R · 60 × 11 1/4</text><rect x="422.8" y="101.1" width="231" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M429.4 114.3h217.8"/><path d="M429.4 127.5h217.8"/><path d="M429.4 151.2h217.8"/><path d="M429.4 163.1h217.8"/></g><rect x="463.3" y="127" width="150" height="21" rx="3" fill="#fff" /><text x="538.3" y="142" text-anchor="middle" fill="#222" >Bottom · 35 × 11 1/4</text><rect x="26" y="176.2" width="231" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M32.6 189.3h217.8"/><path d="M32.6 202.5h217.8"/><path d="M32.6 226.3h217.8"/><path d="M32.6 238.2h217.8"/></g><rect x="63" y="202.1" width="156.9" height="21" rx="3" fill="#fff" /><text x="141.5" y="217.1" text-anchor="middle" fill="#222" >Shelf 1 · 35 × 11 1/4</text><rect x="257.8" y="176.2" width="231" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M264.4 189.3h217.8"/><path d="M264.4 202.5h217.8"/><path d="M264.4 226.3h217.8"/><path d="M264.4 238.2h217.8"/></g><rect x="294.9" y="202.1" width="156.9" height="21" rx="3" fill="#fff" /><text x="373.3" y="217.1" text-anchor="middle" fill="#222" >Shelf 2 · 35 × 11 1/4</text><rect x="26" y="251.2" width="231" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M32.6 264.4h217.8"/><path d="M32.6 277.6h217.8"/><path d="M32.6 301.4h217.8"/><path d="M32.6 313.3h217.8"/></g><rect x="63" y="277.2" width="156.9" height="21" rx="3" fill="#fff" /><text x="141.5" y="292.2" text-anchor="middle" fill="#222" >Shelf 3 · 35 × 11 1/4</text><rect x="257.8" y="251.2" width="231" height="74.2" fill="#e5d8bf" stroke="#6b7278"/><g stroke="#cbb894"><path d="M264.4 264.4h217.8"/><path d="M264.4 277.6h217.8"/><path d="M264.4 301.4h217.8"/><path d="M264.4 313.3h217.8"/></g><rect x="294.9" y="277.2" width="156.9" height="21" rx="3" fill="#fff" /><text x="373.3" y="292.2" text-anchor="middle" fill="#222" >Shelf 4 · 35 × 11 1/4</text><path d="M26 14L659.6 14" fill="none" stroke="#444"/><path d="M26 9L26 19" fill="none" stroke="#444"/><path d="M659.6 9L659.6 19" fill="none" stroke="#444"/><rect x="319.5" y="3" width="46.5" height="21" rx="3" fill="#fff" /><text x="342.8" y="18" text-anchor="middle" fill="#222" >96 in</text><path d="M675.6 26L675.6 342.8" fill="none" stroke="#444"/><path d="M670.6 26L680.6 26" fill="none" stroke="#444"/><path d="M670.6 342.8L680.6 342.8" fill="none" stroke="#444"/><rect x="662.7" y="173.4" width="25.8" height="21" rx="3" fill="#fff" /><text x="675.6" y="188.4" text-anchor="middle" fill="#222" >48</text></svg>
\ No newline at end of file
```
