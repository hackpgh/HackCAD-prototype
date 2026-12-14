---
id: SCR-SHELL-10.CR-1
target: SCR-SHELL-10
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: c55c91056c39
to: fd5641f16459
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,56 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "camera slider — HackCAD", id: "SCR-SHELL-10", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Saved", units: "mm · 0.01", selected: "2 edges", hint: "Click a point, edge or face") tools: {
+  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
+  Separator()
+  ToolButton("Section"); ToolButton("Measure", checked: true)
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Base") { ProcessChip(process: "print") }
+        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
+        TreeWidgetItem("Rail") { ProcessChip(process: "bought") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Motion") }
+} viewport: {
+  VStack { Viewport(picture: "SCR-SHELL-10/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5").ref("F-VIEW-7.AC3")
+} right: {
+  Label("Measure").bold()
+  VBoxLayout(alignment: .leading, spacing: 10) {
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(spacing: 8) { Text("Picks").foregroundStyle(.secondary); Callout(1) }
+      HStack { Text("1  Edge of Base"); Spacer(); ToolButton("✕") }.padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+      HStack { Text("2  Edge of Base"); Spacer(); ToolButton("✕") }.padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+    }
+    .frame(maxWidth: .infinity, alignment: .leading).id("E1")
+    VStack(alignment: .leading, spacing: 2) {
+      HStack(spacing: 8) { Text("Distance").foregroundStyle(.secondary); Callout(2) }
+      HStack(spacing: 8) { Text("52.00 mm").font(.title); Spacer(); Callout(4); PushButton("Copy").id("E4").ref("F-VIEW-7.AC5") }
+    }
+    .frame(maxWidth: .infinity, alignment: .leading).id("E2")
+    Separator()
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { Text("More values").foregroundStyle(.secondary); Callout(3) }
+      ValueRow(name: "Centre to centre", value: "60.00 mm")
+      ValueRow(name: "Along X", value: "52.00 mm")
+      ValueRow(name: "Along Y", value: "0.00 mm")
+      ValueRow(name: "Along Z", value: "0.00 mm")
+    }
+    .frame(maxWidth: .infinity, alignment: .leading).id("E3").ref("F-VIEW-7.AC1")
+    Spacer()
+    HStack(spacing: 8) { Spacer(); Callout(6); HStack(spacing: 8) { PushButton("Clear"); PushButton("Done", default: true) }.id("E6") }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Sketch: base"); Step(label: "Extrude 1"); Step(label: "Hole: bearing"); Step(label: "Holes: M8"); Step(label: "Holes: corners"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,15 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<polygon points="75.0,334.0 464.7,559.0 706.3,419.5 316.6,194.5" fill="#eef0f2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="75.0,370.0 464.7,595.0 464.7,559.0 75.0,334.0" fill="#d9dde2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="464.7,595.0 706.3,455.5 706.3,419.5 464.7,559.0" fill="#c3c9cf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="138.1,338.9 139.8,337.7 141.0,336.3 141.6,334.8 141.6,333.2 141.0,331.7 139.8,330.3 138.1,329.1 136.0,328.1 133.6,327.4 130.9,327.0 128.2,327.0 125.6,327.4 123.1,328.1 121.0,329.1 119.3,330.3 118.1,331.7 117.5,333.2 117.5,334.8 118.1,336.3 119.3,337.7 121.0,338.9 123.1,339.9 125.6,340.6 128.2,341.0 130.9,341.0 133.6,340.6 136.0,339.9" fill="#a9b0b7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="473.3,532.5 475.0,531.2 476.1,529.8 476.7,528.3 476.7,526.7 476.1,525.2 475.0,523.8 473.3,522.5 471.2,521.6 468.7,520.9 466.1,520.5 463.3,520.5 460.7,520.9 458.2,521.6 456.1,522.5 454.4,523.8 453.3,525.2 452.7,526.7 452.7,528.3 453.3,529.8 454.4,531.2 456.1,532.5 458.2,533.4 460.7,534.1 463.3,534.5 466.1,534.5 468.7,534.1 471.2,533.4" fill="#a9b0b7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="325.2,231.0 326.9,229.7 328.1,228.3 328.7,226.8 328.7,225.2 328.1,223.7 326.9,222.3 325.2,221.0 323.1,220.1 320.6,219.4 318.0,219.0 315.3,219.0 312.6,219.4 310.2,220.1 308.0,221.0 306.3,222.3 305.2,223.7 304.6,225.2 304.6,226.8 305.2,228.3 306.3,229.7 308.0,231.0 310.2,231.9 312.6,232.6 315.3,233.0 318.0,233.0 320.6,232.6 323.1,231.9" fill="#a9b0b7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="660.3,424.4 662.0,423.2 663.2,421.8 663.8,420.3 663.8,418.7 663.2,417.2 662.0,415.8 660.3,414.6 658.2,413.6 655.8,412.9 653.1,412.5 650.4,412.5 647.8,412.9 645.3,413.6 643.2,414.6 641.5,415.8 640.3,417.2 639.7,418.7 639.7,420.3 640.3,421.8 641.5,423.2 643.2,424.4 645.3,425.4 647.8,426.1 650.4,426.5 653.1,426.5 655.8,426.1 658.2,425.4" fill="#a9b0b7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="484.2,363.2 491.1,358.2 495.9,352.5 498.4,346.2 498.4,339.8 495.9,333.5 491.1,327.8 484.2,322.8 475.5,318.8 465.5,316.0 454.7,314.5 443.6,314.5 432.7,316.0 422.7,318.8 414.0,322.8 407.1,327.8 402.3,333.5 399.8,339.8 399.8,346.2 402.3,352.5 407.1,358.2 414.0,363.2 422.7,367.2 432.7,370.0 443.6,371.5 454.7,371.5 465.5,370.0 475.5,367.2" fill="#a9b0b7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="262.1,334.0 265.1,331.8 267.3,329.2 268.4,326.4 268.4,323.6 267.3,320.8 265.1,318.2 262.1,316.0 258.2,314.2 253.7,313.0 248.9,312.4 244.0,312.4 239.2,313.0 234.7,314.2 230.9,316.0 227.8,318.2 225.7,320.8 224.6,323.6 224.6,326.4 225.7,329.2 227.8,331.8 230.9,334.0 234.7,335.8 239.2,337.0 244.0,337.6 248.9,337.6 253.7,337.0 258.2,335.8" fill="#a9b0b7" stroke="#1f6fd0" stroke-width="3.2" stroke-linejoin="round" />
+<polygon points="495.9,469.0 499.0,466.8 501.1,464.2 502.2,461.4 502.2,458.6 501.1,455.8 499.0,453.2 495.9,451.0 492.0,449.2 487.6,448.0 482.8,447.4 477.8,447.4 473.0,448.0 468.6,449.2 464.7,451.0 461.6,453.2 459.5,455.8 458.4,458.6 458.4,461.4 459.5,464.2 461.6,466.8 464.7,469.0 468.6,470.8 473.0,472.0 477.8,472.6 482.8,472.6 487.6,472.0 492.0,470.8" fill="#a9b0b7" stroke="#1f6fd0" stroke-width="3.2" stroke-linejoin="round" />
+<path d="M262.1 334.0L464.7 451.0" stroke="#fff" stroke-width="5"/><path d="M262.1 334.0L464.7 451.0" stroke="#5f666d" stroke-width="2"/><circle cx="262.1" cy="334.0" r="4" fill="#5f666d" stroke="#fff"/><circle cx="464.7" cy="451.0" r="4" fill="#5f666d" stroke="#fff"/>
+<rect x="326" y="381" width="74" height="22" rx="3" fill="#fff"/><text x="363" y="396.5" text-anchor="middle" fill="#5f666d">52.00 mm</text>
+<circle cx="417" cy="392" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="417" y="397" text-anchor="middle" font-size="13" fill="#fff" font-weight="700">5</text>
+</svg>
\ No newline at end of file
```
