---
id: SCR-MODEL-04.CR-1
target: SCR-MODEL-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 5b9d2d72f2ef
to: 1d1bd7e0f103
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,47 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-04", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Fully defined", hint: "") tools: {
+  ToolButton("Line"); ToolButton("Rectangle"); ToolButton("Circle"); ToolButton("Arc"); ToolButton("Slot"); ToolButton("Polygon"); ToolButton("Ellipse"); ToolButton("Spline"); ToolButton("Text"); Separator()
+  ToolButton("Project"); ToolButton("Offset"); ToolButton("Trim"); ToolButton("Fillet"); ToolButton("Mirror"); ToolButton("Sketch pattern"); ToolButton("Construction"); Separator()
+  ToolButton("Dimension"); ToolButton("Constrain ▾")
+  Spacer()
+  PushButton("✓ Finish sketch").border(.green, width: 2)
+} left: {
+  LeftPanel {
+    TreeWidgetItem("Tray", expanded: true) {
+      TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
+      TreeWidgetItem("Sketch 1") { Image(systemName: "eye") }.selected()
+      TreeWidgetItem("Sketch 2") { Image(systemName: "eye.slash") }
+    }
+  }
+} viewport: {
+  HBoxLayout(spacing: 8) {
+    HBoxLayout(spacing: 8) {
+      Label("Used by").bold()
+      PushButton("Extrude 1").id("E5"); Callout(5)
+      Text("›"); PushButton("Fillet 2"); Text("›"); PushButton("Shell 1")
+    }
+    .id("E4")
+    Callout(4)
+    Spacer()
+  }
+  .padding(.horizontal, 8).frame(width: 904, height: 36)
+  ViewBanner(kind: "amber") {
+    Text("Editing step 3 of 9 · Sketch 1").bold(); Callout(1)
+    Spacer()
+    SegmentedControl(items: ["Result", "At this step"], selection: "Result").frame(width: 190).id("E3"); Callout(3)
+    PushButton("Back to latest").id("E2"); Callout(2)
+  }
+  .id("E1")
+  ModelView(picture: "SCR-MODEL-04/viewport.svg", cube: "shared/cube-iso.svg", height: 610).id("E6")
+} right: {
+  ToolPanel(title: "Sketch 1") fields: { Text("Select something to see its settings").foregroundStyle(.secondary) } buttons: { Label("") }
+} history: {
+  Step(label: "Plane 1"); Step(label: "Plane 2")
+  ToolButton("Sketch 1").border(.orange, width: 2)
+  Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Fillet 2"); Step(label: "Shell 1"); Step(label: "Sketch 2"); Step(label: "Hole 1")
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 610" width="904" height="610" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="610" fill="#f7f8fa"/><path d="M520.9 323.1L134.9 196.2L309.3 79.3L695.3 206.1z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M520.9 323.1L134.9 196.2M309.3 79.3L695.3 206.1M134.9 196.2L309.3 79.3" fill="none" stroke="#6b7278"/><path d="M570.7 540.7L570.7 393.1L745.1 276.2L745.1 423.8z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M570.7 540.7L570.7 393.1M745.1 276.2L745.1 423.8M570.7 540.7L745.1 423.8" fill="none" stroke="#6b7278"/><path d="M528.7 326.3L520.9 323.1L695.3 206.1L703.1 209.4z" fill="#9ac1ec" stroke="#9ac1ec"/><path d="M528.7 326.3L520.9 323.1M695.3 206.1L703.1 209.4" fill="none" stroke="#6b7278"/><path d="M570.7 393.1L570.1 384.5L744.5 267.6L745.1 276.2z" fill="#718dac" stroke="#718dac"/><path d="M570.7 393.1L570.1 384.5M744.5 267.6L745.1 276.2" fill="none" stroke="#6b7278"/><path d="M536.3 330.7L528.7 326.3L703.1 209.4L710.7 213.8z" fill="#97bde7" stroke="#97bde7"/><path d="M536.3 330.7L528.7 326.3M703.1 209.4L710.7 213.8" fill="none" stroke="#6b7278"/><path d="M570.1 384.5L568.3 375.7L742.6 258.8L744.5 267.6z" fill="#7694b4" stroke="#7694b4"/><path d="M570.1 384.5L568.3 375.7M742.6 258.8L744.5 267.6" fill="none" stroke="#6b7278"/><path d="M543.5 336.3L536.3 330.7L710.7 213.8L717.9 219.4z" fill="#94b9e2" stroke="#94b9e2"/><path d="M543.5 336.3L536.3 330.7M710.7 213.8L717.9 219.4" fill="none" stroke="#6b7278"/><path d="M568.3 375.7L565.3 367L739.6 250L742.6 258.8z" fill="#7b9abc" stroke="#7b9abc"/><path d="M568.3 375.7L565.3 367M739.6 250L742.6 258.8" fill="none" stroke="#6b7278"/><path d="M550.2 342.9L543.5 336.3L717.9 219.4L724.5 226z" fill="#90b4db" stroke="#90b4db"/><path d="M550.2 342.9L543.5 336.3M717.9 219.4L724.5 226" fill="none" stroke="#6b7278"/><path d="M565.3 367L561.2 358.4L735.6 241.5L739.6 250z" fill="#81a1c5" stroke="#81a1c5"/><path d="M565.3 367L561.2 358.4M735.6 241.5L739.6 250" fill="none" stroke="#6b7278"/><path d="M556.1 350.4L550.2 342.9L724.5 226L730.5 233.4z" fill="#8baed4" stroke="#8baed4"/><path d="M556.1 350.4L550.2 342.9M724.5 226L730.5 233.4" fill="none" stroke="#6b7278"/><path d="M561.2 358.4L556.1 350.4L730.5 233.4L735.6 241.5z" fill="#86a8cc" stroke="#86a8cc"/><path d="M561.2 358.4L556.1 350.4M730.5 233.4L735.6 241.5" fill="none" stroke="#6b7278"/><path d="M134.9 397.5L570.7 540.7L570.7 393.1L570.1 384.5L568.3 375.7L565.3 367L561.2 358.4L556.1 350.4L550.2 342.9L543.5 336.3L536.3 330.7L528.7 326.3L520.9 323.1L134.9 196.2z" fill="#93b8e0" stroke="#6b7278"/><path d="M134.9 196.2L520.9 323.1L695.3 206.1L309.3 79.3z" fill="#b5d2f2" stroke="#6b7278"/><clipPath id="c1"><path d="M156.1 194.4L517.2 313.1L674.1 207.9L313 89.2z"/></clipPath><g clip-path="url(#c1)"><path d="M156.1 194.4L517.2 313.1L674.1 207.9L313 89.2z" fill="#617994"/><path d="M156.1 382.3L517.2 501L674.1 395.8L313 277.1z" fill="#7d9cbe" stroke="#6b7278"/><path d="M313 89.2L156.1 194.4L156.1 382.3L313 277.1z" fill="#5d748e" stroke="#5d748e"/><path d="M156.1 194.4L156.1 382.3" fill="none" stroke="#6b7278"/><path d="M674.1 207.9L313 89.2L313 277.1L674.1 395.8z" fill="#7c9abd" stroke="#7c9abd"/><path d="M313 89.2L313 277.1" fill="none" stroke="#6b7278"/></g><path d="M156.1 194.4L517.2 313.1L674.1 207.9L313 89.2z" fill="none" stroke="#6b7278"/><path d="M671.8 392.4L671.5 387.9L670.5 384L668.8 381.1L666.6 379.1L663.9 378.4L661 378.7L657.9 380.3L654.8 382.9L651.8 386.5L649.2 390.8L647 395.7L645.3 400.9L644.3 406.1L643.9 411.1L644.3 415.7L645.3 419.5L647 422.5L649.2 424.4L651.8 425.2L654.8 424.8L657.9 423.2L661 420.6L663.9 417L666.6 412.7L668.8 407.8L670.5 402.6L671.5 397.4z" fill="#4a5560" stroke="#6b7278"/><path d="M508.5 520.3L508.5 372.6L508.5 372.6L507.8 364L506 355.3L503 346.5L498.9 338L493.9 329.9L487.9 322.5L481.3 315.9L474 310.3L466.4 305.8L458.7 302.6L633 185.7L633 185.7L640.8 188.9L648.4 193.4L655.6 199L662.3 205.6L668.2 213L673.3 221.1" fill="none" stroke="#5b4636" stroke-width="1.6" stroke-dasharray="7 5"/><path d="M508.5 372.6L682.8 255.7" fill="none" stroke="#5b4636" stroke-width="1.6" stroke-dasharray="7 5"/><path d="M134.9 397.5L570.7 540.7L745.1 423.8L309.3 280.6z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.1"/><circle cx="134.9" cy="397.5" r="4.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><circle cx="570.7" cy="540.7" r="4.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><circle cx="745.1" cy="423.8" r="4.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><circle cx="309.3" cy="280.6" r="4.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><path d="M120.9 425.5L556.7 568.7M122.5 420.7L119.4 430.2M558.3 564L555.1 573.5" stroke="#444" fill="none"/><rect x="315.3" y="488.1" width="47.1" height="21" rx="3" fill="#fff"/><text x="338.8" y="502.1" font-size="13" fill="#222" text-anchor="middle">70 mm</text><path d="M590.7 560.7L765.1 443.8M587.9 556.6L593.5 564.9M762.3 439.7L767.9 448" stroke="#444" fill="none"/><rect x="654.3" y="493.3" width="47.1" height="21" rx="3" fill="#fff"/><text x="677.9" y="507.3" font-size="13" fill="#222" text-anchor="middle">40 mm</text><circle cx="486.5" cy="439.7" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="486.5" y="444.2" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">6</text></svg>
\ No newline at end of file
```
