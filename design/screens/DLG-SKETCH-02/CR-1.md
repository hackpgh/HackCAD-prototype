---
id: DLG-SKETCH-02.CR-1
target: DLG-SKETCH-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 40ecb73ab97f
to: 89b9c12c7c06
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M80 50V650M110 50V650M140 50V650M170 50V650M200 50V650M230 50V650M260 50V650M290 50V650M320 50V650M350 50V650M380 50V650M410 50V650M440 50V650M470 50V650M500 50V650M530 50V650M560 50V650M590 50V650M620 50V650M650 50V650M680 50V650M710 50V650M740 50V650M770 50V650M800 50V650M830 50V650M80 50H830M80 80H830M80 110H830M80 140H830M80 170H830M80 200H830M80 230H830M80 260H830M80 290H830M80 320H830M80 350H830M80 380H830M80 410H830M80 440H830M80 470H830M80 500H830M80 530H830M80 560H830M80 590H830M80 620H830M80 650H830" stroke="#e1e5ea" fill="none"/><path d="M190 480H520" stroke="#1f6fd0" stroke-width="4" fill="none" stroke-linejoin="round"/><path d="M190 480L140 210" stroke="#1f6fd0" stroke-width="4" fill="none" stroke-linejoin="round"/><circle cx="190" cy="480" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="520" cy="480" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="140" cy="210" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><path d="M190 480V205" stroke="#1f6fd0" stroke-width="2" fill="none" stroke-linejoin="round" stroke-dasharray="6 3"/><path d="M190 462h18v18" stroke="#1f6fd0" stroke-width="1.5" fill="none" stroke-linejoin="round"/><g transform="translate(224 446)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#cfe3fb" stroke="#1f6fd0" stroke-width="2"/><path d="M-5 4H5M0 4V-5" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g><g transform="translate(350 500)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1"/><path d="M-5 0H5" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g><path d="M190 556H520M190 485V561M520 485V561" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M190 556L198.0 559.2L198.0 552.8z" fill="#56606a"/><path d="M520 556L512.0 552.8L512.0 559.2z" fill="#56606a"/><rect x="340.8" y="545" width="28.4" height="22" rx="3" fill="#fff" stroke="none"/><text x="355.0" y="560.5" text-anchor="middle" fill="#222" font-size="13">80</text><path d="M144 222Q166 204 184 214" stroke="#1f6fd0" stroke-width="1.4" fill="none" stroke-linejoin="round" stroke-dasharray="4 3"/><path d="M187 216L179.0 212.8L179.0 219.2z" fill="#1f6fd0"/><path transform="translate(262 232)" d="M0 0V17L4 13.5L7 20L10 18.7L7 12.3H12z" fill="#fff" stroke="#111" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,65 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "phone stand — HackCAD", id: "DLG-SKETCH-02", device: .wide)
+
+SketchWindow() tools: {
+  SketchTools(); Spacer(); FinishSketch()
+} left: {
+  TreePanel {
+    TreeWidgetItem("Sketch: stand side").selected()
+  }
+} viewport: {
+  CanvasStage(picture: "DLG-SKETCH-02/canvas.svg") {
+    HStack(alignment: .top, spacing: 6) {
+      VStack(spacing: 0) {
+        MenuRow(text: "⊥  Perpendicular · Shift+L · Keeps them at 90°", on: true)
+        MenuRow(text: "‖  Parallel · Shift+P · Keeps them pointing the same way")
+        MenuRow(text: "=  Equal · Shift+E · Same length")
+        MenuRow(text: "—  Horizontal · Shift+H · Makes it level")
+        MenuRow(text: "|  Vertical · Shift+V · Makes it upright")
+        MenuRow(text: "═  Collinear · On the same infinite line")
+        MenuRow(text: "┄  Construction · Shift+X · Turns it into a helper line")
+      }
+      .frame(width: 330).background(.surface).border(.separator).shadow(radius: 4).id("E1")
+      Callout(1)
+    }
+    .position(x: 448, y: 320)
+    OtherState(caption: "The Constrain ▾ menu of the toolbar, same selection", width: 220) {
+      HStack(alignment: .top, spacing: 6) {
+        VStack(spacing: 0) {
+          MenuRow(text: "Coincident", off: true)
+          MenuRow(text: "Horizontal")
+          MenuRow(text: "Vertical")
+          MenuRow(text: "Parallel")
+          MenuRow(text: "Perpendicular")
+          MenuRow(text: "Tangent", off: true)
+          MenuRow(text: "Equal")
+          MenuRow(text: "Symmetric", off: true)
+          MenuRow(text: "Midpoint", off: true)
+          MenuRow(text: "Concentric", off: true)
+          MenuRow(text: "Collinear")
+          MenuRow(text: "On curve", off: true)
+          MenuRow(text: "Lock", off: true)
+          MenuRow(text: "Construction")
+        }
+        .frame(width: 164).background(.surface).border(.separator).id("E2")
+        Callout(2)
+      }
+    }
+    .position(x: 772, y: 420)
+  }
+} hint: {
+  Label("")
+  Spacer()
+  ShowToggle()
+} right: {
+  RulesPanel(count: 2) {
+    Text("Base").bold(); RuleRow(glyph: "—", rule: "Base is horizontal"); RuleRow(glyph: "↔", rule: "Base is 80")
+    Text("Back").bold(); Text("Nothing holds this yet").foregroundStyle(.secondary); PushButton("Show valid constraints")
+  }
+} history: {
+  Step(label: "Sketch: stand side", state: "active"); RollbackBar()
+} status: {
+  Label("2 things free: length, angle")
+}
```
