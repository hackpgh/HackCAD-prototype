---
id: SCR-WOOD-01.CR-1
target: SCR-WOOD-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: e093ae949139
to: 67daf9ff5d20
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/maple.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 60 50" width="60" height="50" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="60" height="50" fill="#f1f3f5"/><g><path d="M4 26L34 8l22 10L26 37z" fill="#eee5d2" stroke="#6b7278"/><path d="M4 26l22 11v9L4 32z" fill="#cfc2a6" stroke="#6b7278"/><path d="M26 37L56 18v6L26 43z" fill="#cfc2a6" stroke="#6b7278"/><path d="M12 28L40 12M19 32L47 15" stroke="#cfc2a6" fill="none"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,72 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-01", device: .wide)
+
+AppWindow(selected: "Walnut 4/4, rough", hint: "Double-click a card to use its stock, or drag it into the view") tools: {
+  WoodTools()
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut") }
+        TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  HBoxLayout(spacing: 8) { Label("Library"); Spacer(); Callout(1) }
+  VStack(alignment: .leading, spacing: 6) {
+    Text("▾ Lumber").bold()
+    StockCard(picture: "SCR-WOOD-01/walnut.svg", name: "Walnut 4/4, rough", size: "actual 1 1/16 in · 8 × 96", selected: true)
+    HStack(spacing: 6) { PushButton("Use this stock", default: true).id("E2"); Callout(2); Spacer() }
+    StockCard(picture: "SCR-WOOD-01/maple.svg", name: "Maple 12/4, rough", size: "actual 3 in · 6 × 96")
+    HStack { PushButton("Use this stock"); Spacer() }
+    Text("▾ Sheet goods").bold()
+    StockCard(picture: "SCR-WOOD-01/plywood.svg", name: "Plywood, 3/4 in (birch)", size: "actual 0.71 in · 48 × 96")
+    HStack { PushButton("Use this stock"); Spacer() }
+    Text("▸ Hardware").bold()
+  }
+  .padding(6).frame(maxWidth: .infinity).border(.separator).id("E1")
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-WOOD-01/viewport.svg", cube: "shared/cube-iso.svg")
+    VStack { Floating(width: 560) {
+      HStack(spacing: 8) { Text("Stock").font(.headline); Callout(5) }
+      TableWidget(columns: ["Name", "Rough", "Milled", "Parts", ""],
+                  rows: [["Walnut 4/4", "1 1/16 in", "3/4 in", "8", "✓ project stock"],
+                         ["Maple 12/4", "3 in", "2 1/4 in square", "4", ""]], selection: [0])
+    } }
+    .padding(.leading, 210).padding(.top, 16).id("E5")
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    Text("Walnut 4/4, rough").font(.headline)
+    HStack(spacing: 8) { Text("Mill to").bold(); Callout(4) }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { RadioButton("Thickness", checked: true).frame(width: 92); LineEdit("3/4").frame(maxWidth: .infinity).state(.focused) }
+      HStack(spacing: 8) { RadioButton("Square").frame(width: 92); LineEdit(placeholderText: "size or parameter").frame(maxWidth: .infinity) }
+    }
+    .id("E4")
+    Separator()
+    HStack(spacing: 8) { Text("Edit sizes").bold(); Callout(6) }
+    VStack(alignment: .leading, spacing: 6) {
+      FormLayout {
+        FormRow("Actual thickness:") { LineEdit("1 1/16 in") }
+        FormRow("Width:") { LineEdit("8 in") }
+        FormRow("Length:") { LineEdit("96 in") }
+      }
+      HStack { Spacer(); PushButton("Reset to library") }
+    }
+    .id("E6")
+    Separator()
+    HStack(spacing: 8) { PushButton("Set as project stock").id("E3"); Callout(3); Spacer() }
+    Spacer()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Parameters"); Step(label: "Stock: walnut", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/plywood.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 60 50" width="60" height="50" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="60" height="50" fill="#f1f3f5"/><path d="M4 20L34 6l22 12L26 34z" fill="#eee0c2" stroke="#6b7278"/><path d="M4 20l22 14v9L4 29z" fill="#d8cdb8" stroke="#6b7278"/><path d="M26 34L56 18v9L26 43z" fill="#c9b994" stroke="#6b7278"/><path d="M4 23l22 14L56 21M4 26l22 14L56 24" stroke="#8f7f60" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M153.3 242.4L751.8 588" fill="none" stroke="#e3e7eb"/><path d="M120 261.6L718.6 607.2" fill="none" stroke="#e3e7eb"/><path d="M86.7 280.8L685.3 626.4" fill="none" stroke="#e3e7eb"/><path d="M53.5 300L652.1 645.6" fill="none" stroke="#e3e7eb"/><path d="M20.2 319.2L618.8 664.8" fill="none" stroke="#e3e7eb"/><path d="M-13 338.4L585.6 684" fill="none" stroke="#e3e7eb"/><path d="M-46.3 357.6L552.3 703.2" fill="none" stroke="#e3e7eb"/><path d="M153.3 242.4L-46.3 357.6" fill="none" stroke="#e3e7eb"/><path d="M219.8 280.8L20.2 396" fill="none" stroke="#e3e7eb"/><path d="M286.3 319.2L86.7 434.4" fill="none" stroke="#e3e7eb"/><path d="M352.8 357.6L153.3 472.8" fill="none" stroke="#e3e7eb"/><path d="M419.3 396L219.8 511.2" fill="none" stroke="#e3e7eb"/><path d="M485.8 434.4L286.3 549.6" fill="none" stroke="#e3e7eb"/><path d="M552.3 472.8L352.8 588" fill="none" stroke="#e3e7eb"/><path d="M618.8 511.2L419.3 626.4" fill="none" stroke="#e3e7eb"/><path d="M685.3 549.6L485.8 664.8" fill="none" stroke="#e3e7eb"/><path d="M751.8 588L552.3 703.2" fill="none" stroke="#e3e7eb"/><path d="M120 293.2L652.1 600.4L607.7 626L75.7 318.8z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M75.7 325.6L607.7 632.8L607.7 626L75.7 318.8z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M652.1 607.2L607.7 632.8L607.7 626L652.1 600.4z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M116.7 301.5L274.6 395.9L468.1 501.9L636.6 603" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M108.4 306.3L266.3 400.7L459.7 506.7L628.2 607.8" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M97.8 312.4L255.8 406.8L449.2 512.7L617.7 613.9" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M89 317.5L246.9 411.9L440.4 517.9L608.8 619" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M59.7 353.6L591.7 660.8" fill="none" stroke="#444"/><path d="M56.7 348.6L62.7 358.6" fill="none" stroke="#444"/><path d="M588.7 655.8L594.7 665.8" fill="none" stroke="#444"/><rect x="302.4" y="496.2" width="46.5" height="21" rx="3" fill="#fff" /><text x="325.7" y="511.2" text-anchor="middle" fill="#222" >96 in</text><path d="M666.1 615.2L621.7 640.8" fill="none" stroke="#444"/><path d="M663.1 620.2L669.1 610.2" fill="none" stroke="#444"/><path d="M618.7 645.8L624.7 635.8" fill="none" stroke="#444"/><rect x="652.3" y="638.2" width="39.6" height="21" rx="3" fill="#fff" /><text x="672.1" y="653.2" text-anchor="middle" fill="#222" >8 in</text><circle cx="120" cy="293.2" r="4" fill="#fff" stroke="#444"/><rect x="95.3" y="262.2" width="53.4" height="21" rx="3" fill="#fff" /><text x="122" y="277.2" text-anchor="middle" fill="#222" >Origin</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/walnut.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 60 50" width="60" height="50" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="60" height="50" fill="#f1f3f5"/><g><path d="M4 26L34 8l22 10L26 37z" fill="#c8ac8b" stroke="#6b7278"/><path d="M4 26l22 11v6L4 32z" fill="#a5876a" stroke="#6b7278"/><path d="M26 37L56 18v6L26 43z" fill="#a5876a" stroke="#6b7278"/><path d="M12 28L40 12M19 32L47 15" stroke="#a5876a" fill="none"/></g></svg>
\ No newline at end of file
```
