---
id: SCR-SKETCH-07.CR-1
target: SCR-SKETCH-07
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: bc18c7ea6a1b
to: c6ff0c53caae
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M50 80V620M80 80V620M110 80V620M140 80V620M170 80V620M200 80V620M230 80V620M260 80V620M290 80V620M320 80V620M350 80V620M380 80V620M410 80V620M50 80H410M50 110H410M50 140H410M50 170H410M50 200H410M50 230H410M50 260H410M50 290H410M50 320H410M50 350H410M50 380H410M50 410H410M50 440H410M50 470H410M50 500H410M50 530H410M50 560H410M50 590H410M50 620H410" stroke="#e1e5ea" fill="none"/><path d="M70 150H390V550H70z" stroke="#6b7278" stroke-width="1.3" fill="#d4d9de" stroke-linejoin="round"/><circle cx="230" cy="350" r="60" stroke="#1b1f23" stroke-width="2.2" fill="#fff"/><circle cx="145" cy="265" r="13" stroke="#1b1f23" stroke-width="2.2" fill="#fff"/><circle cx="145" cy="435" r="13" stroke="#1b1f23" stroke-width="2.2" fill="#fff"/><circle cx="315" cy="265" r="13" stroke="#1b1f23" stroke-width="2.2" fill="#fff"/><circle cx="315" cy="435" r="13" stroke="#1b1f23" stroke-width="2.2" fill="#fff"/><path d="M145 492H315M145 445V497M315 445V497" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M145 492L153.0 495.2L153.0 488.8z" fill="#56606a"/><path d="M315 492L307.0 488.8L307.0 495.2z" fill="#56606a"/><rect x="215.8" y="481" width="28.4" height="22" rx="3" fill="#fff" stroke="none"/><text x="230.0" y="496.5" text-anchor="middle" fill="#222" font-size="13">31</text><path d="M108 265V435M135 265H103M135 435H103" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M108 265L111.2 273.0L104.8 273.0z" fill="#56606a"/><path d="M108 435L104.8 427.0L111.2 427.0z" fill="#56606a"/><rect x="93.8" y="339.0" width="28.4" height="22" rx="3" fill="#fff" stroke="none"/><text x="108" y="354.5" text-anchor="middle" fill="#222" font-size="13">31</text><path d="M289 340L316 334" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M289 340L297.0 343.2L297.0 336.8z" fill="#56606a"/><rect x="322.2" y="321" width="35.6" height="22" rx="3" fill="#fff" stroke="none"/><text x="340" y="336.5" text-anchor="middle" fill="#222" font-size="13">Ø22</text><path d="M218 350H242M230 338V362" stroke="#8a929a" stroke-width="1.2" fill="none" stroke-linejoin="round"/><circle cx="230" cy="350" r="4" stroke="#8a929a" stroke-width="1.2" fill="#fff"/><path d="M500 200H840V500H500z" stroke="#6b7278" stroke-width="1.3" fill="#9cc3ee" stroke-linejoin="round"/><circle cx="670" cy="350" r="60" stroke="#3a4148" stroke-width="1.8" fill="#f7f8fa"/><circle cx="585" cy="265" r="13" stroke="#3a4148" stroke-width="1.8" fill="#f7f8fa"/><circle cx="585" cy="435" r="13" stroke="#3a4148" stroke-width="1.8" fill="#f7f8fa"/><circle cx="755" cy="265" r="13" stroke="#3a4148" stroke-width="1.8" fill="#f7f8fa"/><circle cx="755" cy="435" r="13" stroke="#3a4148" stroke-width="1.8" fill="#f7f8fa"/><text x="230" y="574" text-anchor="middle" fill="#222" font-size="13" font-weight="600">Plate · Hole pattern</text><text x="670" y="524" text-anchor="middle" fill="#222" font-size="13" font-weight="600">Motor mount</text><g transform="translate(670 350)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1"/><path d="M-1 -2H-3a2.5 2.5 0 0 0 0 5H-1M1 -2H3a2.5 2.5 0 0 1 0 5H1M-2 .5H2" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,46 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "camera slider — HackCAD", id: "SCR-SKETCH-07", device: .wide)
+
+SketchWindow() tools: {
+  SketchTools(); Spacer(); FinishSketch()
+} left: {
+  TreePanel {
+    TreeWidgetItem("Plate") { ProcessChip(process: "CNC") }
+    TreeWidgetItem("Hole pattern").selected()
+    TreeWidgetItem("Motor mount") { ProcessChip(process: "print") }
+    HStack { LinkChip(); Spacer() }.padding(.leading, 20).padding(.vertical, 2)
+    TreeWidgetItem("Idler end") { ProcessChip(process: "print") }
+    HStack { LinkChip(); Spacer() }.padding(.leading, 20).padding(.vertical, 2)
+    TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
+    HStack { LinkChip(); Spacer() }.padding(.leading, 20).padding(.vertical, 2)
+  }
+} viewport: {
+  CanvasStage(picture: "SCR-SKETCH-07/canvas.svg") {
+    HStack(spacing: 8) {
+      HStack(spacing: 6) { Image(systemName: "link"); Text("Changes affect 3 parts").bold() }.foregroundStyle(.black).padding(.horizontal, 12).padding(.vertical, 6).background(.yellow).border(.orange).cornerRadius(3).id("E3")
+      Callout(3)
+    }
+    .position(x: 380, y: 34)
+    HStack(spacing: 6) { LinkChip().id("E1"); Callout(1) }.position(x: 660, y: 180)
+    HStack(spacing: 6) {
+      VStack(spacing: 0) { MenuRow(text: "Unlink", on: true) }.frame(width: 110).background(.surface).border(.separator).shadow(radius: 3).id("E2")
+      Callout(2)
+    }
+    .position(x: 634, y: 210)
+  }
+} hint: {
+  Label("")
+  Spacer()
+  ShowToggle()
+} right: {
+  RulesPanel(count: 5) {
+    Text("Centre hole").bold(); RuleRow(glyph: "Ø", rule: "Diameter is 22"); RuleRow(glyph: "⌖", rule: "Locked to origin")
+    Text("Corner holes").bold(); RuleRow(glyph: "=", rule: "Corner holes are equal"); RuleRow(glyph: "↔", rule: "Spacing is 31"); RuleRow(glyph: "↕", rule: "Spacing is 31")
+  }
+} history: {
+  Step(label: "Plate"); Step(label: "Hole pattern", state: "active"); Step(label: "Holes"); LinkChip(); Step(label: "Motor mount"); RollbackBar()
+} status: {
+  Label("Fully defined")
+}
```
