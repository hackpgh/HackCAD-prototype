---
id: SCR-WOOD-02.CR-1
target: SCR-WOOD-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 46861602ff99
to: 882f7f46864a
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,58 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "router table top — HackCAD", id: "SCR-WOOD-02", device: .wide)
+
+AppWindow(selected: "Sheet: Plywood, 3/4 in (birch)", hint: "Drag a rectangle on the sheet, then type the two sizes · Tab moves between them") tools: {
+  WoodTools(active: "Cut from stock")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Stock: Plywood, 3/4 in")
+        TreeWidgetItem("Part 1").selected()
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-WOOD-02/viewport.svg", cube: "shared/cube-top.svg").id("E2")
+    HStack(spacing: 8) {
+      VStack(spacing: 6) {
+        HStack(spacing: 6) { Label("Length").frame(width: 48); LineEdit("20 in").frame(width: 80).state(.focused) }
+        HStack(spacing: 6) { Label("Width").frame(width: 48); LineEdit("14 in").frame(width: 80) }
+      }
+      .padding(8).background(.background).border(.blue).cornerRadius(4).id("E1")
+      Callout(1)
+    }
+    .padding(.leading, 250).padding(.top, 186)
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 12) {
+    StepCard(title: "Cut from stock", done: ["1 Pick the stock"], now: "2 Draw the outline", next: ["3 Name the part"])
+    HStack(spacing: 8) { Text("Grain").bold(); Callout(3) }
+    VStack(alignment: .leading, spacing: 6) {
+      RadioButton("along the 20 in side", checked: true)
+      RadioButton("along the 14 in side")
+    }
+    .id("E3")
+    HStack(spacing: 8) { Text("Name").bold(); LineEdit("Part 1").id("E4"); Callout(4) }
+    Separator()
+    HStack(spacing: 8) { Text("Saw cut").bold(); Callout(5) }
+    VStack(alignment: .leading, spacing: 4) {
+      Text("1/8 in · from Table saw")
+      Text("The saw turns this much wood into dust at each cut").foregroundStyle(.secondary)
+    }
+    .id("E5")
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: plywood"); Step(label: "Cut: Part 1 · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><rect x="68" y="170" width="768" height="384" fill="#eadfc6" stroke="#6b7278" stroke-width="1.3"/><g stroke="#d3c4a0" fill="none"><path d="M72 194q190 -9 380 0t380 0"/><path d="M72 218q190 9 380 0t380 0"/><path d="M72 242q190 -9 380 0t380 0"/><path d="M72 266q190 9 380 0t380 0"/><path d="M72 290q190 -9 380 0t380 0"/><path d="M72 314q190 9 380 0t380 0"/><path d="M72 338q190 -9 380 0t380 0"/><path d="M72 362q190 9 380 0t380 0"/><path d="M72 386q190 -9 380 0t380 0"/><path d="M72 410q190 9 380 0t380 0"/><path d="M72 434q190 -9 380 0t380 0"/><path d="M72 458q190 9 380 0t380 0"/><path d="M72 482q190 -9 380 0t380 0"/><path d="M72 506q190 9 380 0t380 0"/><path d="M72 530q190 -9 380 0t380 0"/></g><path d="M228 170h3v115H68v-3h160z" fill="#e8590c" fill-opacity=".45"/><rect x="68" y="170" width="160" height="112" fill="#1f6fd0" fill-opacity=".22" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3"/><g stroke="#1f6fd0" stroke-opacity=".45" fill="none"><path d="M74 186h148"/><path d="M74 202h148"/><path d="M74 218h148"/><path d="M74 256h148"/><path d="M74 270h148"/></g><path d="M128 237h72" stroke="#1f6fd0" stroke-width="2.5"/><path d="M212 237l-13-6v12z" fill="#1f6fd0"/><rect x="76.8" y="226" width="46.5" height="21" rx="3" fill="#fff" /><text x="100" y="241" text-anchor="middle" fill="#1f6fd0" >grain</text><path d="M68 154L228 154" fill="none" stroke="#444"/><path d="M68 149L68 159" fill="none" stroke="#444"/><path d="M228 149L228 159" fill="none" stroke="#444"/><rect x="124.8" y="143" width="46.5" height="21" rx="3" fill="#fff" /><text x="148" y="158" text-anchor="middle" fill="#222" >20 in</text><path d="M50 170L50 282" fill="none" stroke="#444"/><path d="M45 170L55 170" fill="none" stroke="#444"/><path d="M45 282L55 282" fill="none" stroke="#444"/><rect x="37.1" y="215" width="25.8" height="21" rx="3" fill="#fff" /><text x="50" y="230" text-anchor="middle" fill="#222" >14</text><circle cx="148" cy="200" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="148" y="205" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">2</text><circle cx="228" cy="282" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><path d="M68 576L836 576" fill="none" stroke="#444"/><path d="M68 571L68 581" fill="none" stroke="#444"/><path d="M836 571L836 581" fill="none" stroke="#444"/><rect x="428.8" y="565" width="46.5" height="21" rx="3" fill="#fff" /><text x="452" y="580" text-anchor="middle" fill="#222" >96 in</text><text x="452" y="610" text-anchor="middle" fill="#222" >Plywood, 3/4 in (birch) · 48 × 96</text></svg>
\ No newline at end of file
```
