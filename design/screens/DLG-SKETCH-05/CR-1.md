---
id: DLG-SKETCH-05.CR-1
target: DLG-SKETCH-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: b9fc33e68d95
to: a24817f45637
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/add.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 150 84" width="150" height="84" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="150" height="84" fill="#ffffff"/><path d="M10 8H140V76H10z" stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"/><path d="M50 22H98V58H50zM22 33h16v16h-16z" stroke="#1f6fd0" stroke-width="1.8" fill="none" stroke-linejoin="round"/><circle cx="119" cy="31" r="4.5" stroke="#1f6fd0" stroke-width="1.6" fill="none"/><circle cx="129" cy="41" r="4.5" stroke="#1f6fd0" stroke-width="1.6" fill="none"/><circle cx="119" cy="51" r="4.5" stroke="#1f6fd0" stroke-width="1.6" fill="none"/><circle cx="109" cy="41" r="4.5" stroke="#1f6fd0" stroke-width="1.6" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M50 50V650M80 50V650M110 50V650M140 50V650M170 50V650M200 50V650M230 50V650M260 50V650M290 50V650M320 50V650M350 50V650M380 50V650M410 50V650M440 50V650M470 50V650M500 50V650M530 50V650M560 50V650M590 50V650M620 50V650M650 50V650M680 50V650M710 50V650M740 50V650M770 50V650M800 50V650M830 50V650M860 50V650M50 50H860M50 80H860M50 110H860M50 140H860M50 170H860M50 200H860M50 230H860M50 260H860M50 290H860M50 320H860M50 350H860M50 380H860M50 410H860M50 440H860M50 470H860M50 500H860M50 530H860M50 560H860M50 590H860M50 620H860M50 650H860" stroke="#e1e5ea" fill="none"/><path d="M130 170H590a30 30 0 0 1 30 30V470a30 30 0 0 1 -30 30H130a30 30 0 0 1 -30 -30V200a30 30 0 0 1 30 -30z" stroke="#1b1f23" stroke-width="2.4" fill="#dfe9f5" stroke-linejoin="round"/><circle cx="130" cy="200" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><circle cx="130" cy="470" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><circle cx="590" cy="200" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><circle cx="590" cy="470" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><path d="M100 556H620M100 505V561M620 505V561" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M100 556L108.0 559.2L108.0 552.8z" fill="#56606a"/><path d="M620 556L612.0 552.8L612.0 559.2z" fill="#56606a"/><rect x="342.2" y="545" width="35.6" height="22" rx="3" fill="#fff" stroke="none"/><text x="360.0" y="560.5" text-anchor="middle" fill="#222" font-size="13">120</text><path d="M66 170V500M95 170H61M95 500H61" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M66 170L69.2 178.0L62.8 178.0z" fill="#56606a"/><path d="M66 500L62.8 492.0L69.2 492.0z" fill="#56606a"/><rect x="51.8" y="324.0" width="28.4" height="22" rx="3" fill="#fff" stroke="none"/><text x="66" y="339.5" text-anchor="middle" fill="#222" font-size="13">65</text><path d="M250 250H470V400H250zM160 300h50v50h-50z" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-linejoin="round" stroke-dasharray="2 3"/><circle cx="545" cy="295" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><circle cx="575" cy="325" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><circle cx="545" cy="355" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><circle cx="515" cy="325" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><path transform="translate(470 400)" d="M0 0V17L4 13.5L7 20L10 18.7L7 12.3H12z" fill="#fff" stroke="#111" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,55 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "pocket arcade — HackCAD", id: "DLG-SKETCH-05", device: .wide)
+
+SketchWindow() tools: {
+  SketchTools(); Spacer(); FinishSketch()
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Sketches") {
+    Tab("Parts") { Label("") }
+    Tab("Sketches") {
+      VStack(alignment: .leading, spacing: 8) {
+        SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times", selected: true)
+        SketchCard(picture: "SCR-SKETCH-06/board.svg", name: "Board outline", part: "Main board", used: "Used 2 times")
+        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times")
+        Spacer()
+      }
+    }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
+} viewport: {
+  CanvasStage(picture: "DLG-SKETCH-05/canvas.svg") {
+    Popup(width: 408) {
+      Text("How do you want to use this sketch?").bold()
+      HStack(alignment: .top, spacing: 10) {
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 6) { Image("DLG-SKETCH-05/add.svg").resizable().frame(width: 140, height: 78); Callout(1) }
+          Text("Add to this sketch").bold(); Text("Copy the lines here to edit").font(.caption)
+        }
+        .padding(8).frame(width: 188, height: 156, alignment: .topLeading).border(.separator).cornerRadius(3).id("E1")
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 6) { Image("DLG-SKETCH-05/ref.svg").resizable().frame(width: 140, height: 78); Callout(2) }
+          Text("Show as reference").bold(); Text("Line up with it, never part of this sketch").font(.caption)
+        }
+        .padding(8).frame(width: 188, height: 156, alignment: .topLeading).border(.separator).cornerRadius(3).id("E2")
+      }
+    }
+    .position(x: 684, y: 510)
+  }
+} hint: {
+  Label("")
+  Spacer()
+  ShowToggle()
+} right: {
+  RulesPanel(count: 4) {
+    Text("Board outline").bold(); RuleRow(glyph: "—", rule: "Top edge is horizontal"); RuleRow(glyph: "|", rule: "Right edge is vertical"); RuleRow(glyph: "↔", rule: "Width is 120"); RuleRow(glyph: "↕", rule: "Height is 65")
+  }
+} history: {
+  Step(label: "Case shell"); Step(label: "Sketch: board outline", state: "active"); RollbackBar()
+} status: {
+  Label("Fully defined")
+}
--- /dev/null
+++ b/ref.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 150 84" width="150" height="84" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="150" height="84" fill="#ffffff"/><path d="M10 8H140V76H10z" stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"/><path d="M50 22H98V58H50zM22 33h16v16h-16z" stroke="#8e44c9" stroke-width="1.8" fill="none" stroke-linejoin="round" stroke-dasharray="5 3"/><circle cx="119" cy="31" r="4.5" stroke="#8e44c9" stroke-width="1.6" fill="none" stroke-dasharray="5 3"/><circle cx="129" cy="41" r="4.5" stroke="#8e44c9" stroke-width="1.6" fill="none" stroke-dasharray="5 3"/><circle cx="119" cy="51" r="4.5" stroke="#8e44c9" stroke-width="1.6" fill="none" stroke-dasharray="5 3"/><circle cx="109" cy="41" r="4.5" stroke="#8e44c9" stroke-width="1.6" fill="none" stroke-dasharray="5 3"/><text x="74" y="44" text-anchor="middle" fill="#8e44c9" font-size="11" font-weight="600">REF</text></svg>
\ No newline at end of file
```
