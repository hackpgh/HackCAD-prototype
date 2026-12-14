---
id: SCR-SKETCH-05.CR-1
target: SCR-SKETCH-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: c36cc26ca789
to: 311da6d87332
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M80 50V650M110 50V650M140 50V650M170 50V650M200 50V650M230 50V650M260 50V650M290 50V650M320 50V650M350 50V650M380 50V650M410 50V650M440 50V650M470 50V650M500 50V650M530 50V650M560 50V650M590 50V650M620 50V650M650 50V650M680 50V650M710 50V650M740 50V650M770 50V650M800 50V650M830 50V650M80 50H830M80 80H830M80 110H830M80 140H830M80 170H830M80 200H830M80 230H830M80 260H830M80 290H830M80 320H830M80 350H830M80 380H830M80 410H830M80 440H830M80 470H830M80 500H830M80 530H830M80 560H830M80 590H830M80 620H830M80 650H830" stroke="#e1e5ea" fill="none"/><path d="M165.8 180h572.4a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 31.799999999999997v166.95a79.5 79.5 0 0 1 -79.5 79.5h-477.0a79.5 79.5 0 0 1 -79.5 -79.5v-166.95a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 -31.799999999999997z" stroke="#6b7278" stroke-width="1.4" fill="#9cc3ee" stroke-linejoin="round"/><path d="M319.5 227.7h265.0v164.29999999999998h-265.0z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><path d="M205.55 248.9h42.4v42.4h42.4v42.4h-42.4v42.4h-42.4v-42.4h-42.4v-42.4h42.4z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><path d="M332 438H572" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round" stroke-dasharray="5 4"/><text x="452" y="438" text-anchor="middle" font-size="36" font-weight="700" letter-spacing="2" fill="#f7fbff" stroke="#1f6fd0" stroke-width="1.6">POCKET</text><circle cx="452" cy="438" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><path d="M544 412H572M544 438H572M562 398V412M562 438V452" stroke="#333" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M562 412L558.8 404.0L565.2 404.0z" fill="#333"/><path d="M562 438L565.2 446.0L558.8 446.0z" fill="#333"/><rect x="576.0" y="414" width="56.0" height="22" rx="3" fill="#fff" stroke="none"/><text x="604" y="429.5" text-anchor="middle" fill="#222" font-size="13">10 mm</text><circle cx="676" cy="271" r="17" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa"/><circle cx="718" cy="313" r="17" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa"/><circle cx="676" cy="355" r="17" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa"/><circle cx="634" cy="313" r="17" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,37 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "pocket arcade — HackCAD", id: "SCR-SKETCH-05", device: .wide)
+
+SketchWindow() tools: {
+  SketchTools(active: "Text"); Spacer(); FinishSketch()
+} left: {
+  TreePanel {
+    TreeWidgetItem("Case") { ProcessChip(process: "print") }
+    TreeWidgetItem("Main board") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Sketch: label").selected()
+  }
+} viewport: {
+  CanvasStage(picture: "SCR-SKETCH-05/canvas.svg") { Label("") }
+} hint: {
+  Label("")
+  Spacer()
+  ShowToggle()
+} right: {
+  Label("Text").bold()
+  VStack(alignment: .leading, spacing: 10) {
+    FormLayout {
+      FormRow("Words:") { LineEdit("POCKET").state(.focused).id("E1"); Callout(1) }
+      FormRow("Font:") { ComboBox(items: ["Inter Bold"], currentText: "Inter Bold").bold().id("E2"); Callout(2) }
+      FormRow("Height:") { LineEdit("10 mm").id("E3"); Callout(3) }
+    }
+    HStack(spacing: 6) { Label("Align:"); HStack(spacing: 0) { PushButton("Left"); PushButton("Centre", checked: true); PushButton("Right") }.id("E4"); Callout(4) }
+    Spacer()
+    HStack(spacing: 8) { Spacer(); Callout(5); HStack(spacing: 8) { PushButton("Cancel"); PushButton("OK", default: true) }.id("E5") }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Case shell"); Step(label: "Openings"); Step(label: "Sketch: label", state: "active"); RollbackBar()
+} status: {
+  Label("Fully defined")
+}
```
