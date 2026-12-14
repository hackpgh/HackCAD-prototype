---
id: DLG-SKETCH-03.CR-1
target: DLG-SKETCH-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 9027cb249d25
to: d2ce7c3782d8
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M50 50V650M80 50V650M110 50V650M140 50V650M170 50V650M200 50V650M230 50V650M260 50V650M290 50V650M320 50V650M350 50V650M380 50V650M410 50V650M440 50V650M470 50V650M500 50V650M530 50V650M560 50V650M590 50V650M620 50V650M650 50V650M680 50V650M710 50V650M740 50V650M770 50V650M800 50V650M830 50V650M860 50V650M50 50H860M50 80H860M50 110H860M50 140H860M50 170H860M50 200H860M50 230H860M50 260H860M50 290H860M50 320H860M50 350H860M50 380H860M50 410H860M50 440H860M50 470H860M50 500H860M50 530H860M50 560H860M50 590H860M50 620H860M50 650H860" stroke="#e1e5ea" fill="none"/><path d="M110 230H470V450H110z" stroke="#1b1f23" stroke-width="2.4" fill="#dfe9f5" stroke-linejoin="round"/><path d="M290 230V450" stroke="#1b1f23" stroke-width="2.2" fill="none" stroke-linejoin="round"/><path d="M110 230H470" stroke="#d32f2f" stroke-width="3.4" fill="none" stroke-linejoin="round"/><rect x="106" y="226" width="8" height="8" fill="#1b1f23"/><rect x="466" y="226" width="8" height="8" fill="#1b1f23"/><rect x="106" y="446" width="8" height="8" fill="#1b1f23"/><rect x="466" y="446" width="8" height="8" fill="#1b1f23"/><rect x="286" y="226" width="8" height="8" fill="#1b1f23"/><rect x="286" y="446" width="8" height="8" fill="#1b1f23"/><path d="M110 150H470M110 225V145M470 225V145" stroke="#d32f2f" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M110 150L118.0 153.2L118.0 146.8z" fill="#d32f2f"/><path d="M470 150L462.0 146.8L462.0 153.2z" fill="#d32f2f"/><rect x="275.8" y="139" width="28.4" height="22" rx="11" fill="#fff" stroke="#d32f2f"/><text x="290.0" y="154.5" text-anchor="middle" fill="#d32f2f" font-size="13">50</text><path d="M110 190H290M110 225V185M290 225V185" stroke="#d32f2f" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M110 190L118.0 193.2L118.0 186.8z" fill="#d32f2f"/><path d="M290 190L282.0 186.8L282.0 193.2z" fill="#d32f2f"/><rect x="185.8" y="179" width="28.4" height="22" rx="11" fill="#fff" stroke="#d32f2f"/><text x="200.0" y="194.5" text-anchor="middle" fill="#d32f2f" font-size="13">30</text><path d="M290 190H470M290 225V185M470 225V185" stroke="#d32f2f" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M290 190L298.0 193.2L298.0 186.8z" fill="#d32f2f"/><path d="M470 190L462.0 186.8L462.0 193.2z" fill="#d32f2f"/><rect x="365.8" y="179" width="28.4" height="22" rx="11" fill="#fff" stroke="#d32f2f"/><text x="380.0" y="194.5" text-anchor="middle" fill="#d32f2f" font-size="13">30</text><path d="M66 230V450M105 230H61M105 450H61" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M66 230L69.2 238.0L62.8 238.0z" fill="#56606a"/><path d="M66 450L62.8 442.0L69.2 442.0z" fill="#56606a"/><rect x="51.8" y="329.0" width="28.4" height="22" rx="3" fill="#fff" stroke="none"/><text x="66" y="344.5" text-anchor="middle" fill="#222" font-size="13">40</text><g transform="translate(290 470)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1"/><path d="M0 -5V5" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g><g transform="translate(380 436)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1"/><path d="M-5 0H5" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g><path d="M98 450H122M110 438V462" stroke="#8a929a" stroke-width="1.2" fill="none" stroke-linejoin="round"/><circle cx="110" cy="450" r="4" stroke="#8a929a" stroke-width="1.2" fill="#fff"/><path d="M332 139l9 16h-18z" fill="#fff" stroke="#d32f2f" stroke-width="1.6" stroke-linejoin="round"/><path d="M332 145v5M332 152v1" stroke="#d32f2f" stroke-width="1.6"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,39 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "battery box — HackCAD", id: "DLG-SKETCH-03", device: .wide)
+
+SketchWindow() tools: {
+  SketchTools(active: "Dimension"); Spacer(); FinishSketch()
+} left: {
+  TreePanel {
+    TreeWidgetItem("Sketch: box base").selected()
+  }
+} viewport: {
+  CanvasStage(picture: "DLG-SKETCH-03/canvas.svg") {
+    Popup(width: 350, tint: .red) {
+      HStack(spacing: 6) { Text("⚠ These rules disagree").bold().foregroundStyle(.red).id("E1"); Callout(1) }
+      HStack(spacing: 6) { Text("Width is 50, but the two halves are 30 + 30 = 60").id("E2"); Callout(2) }
+      HStack(spacing: 6) { PushButton("Keep 50 · removes: right half is 30").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+      HStack(spacing: 6) { PushButton("Keep 60").frame(maxWidth: .infinity).id("E4"); Callout(4) }
+      HStack(spacing: 6) { PushButton("Show (60), don't enforce it").frame(maxWidth: .infinity).id("E5"); Callout(5) }
+    }
+    .position(x: 694, y: 256)
+  }
+} hint: {
+  Label("")
+  Spacer()
+  ShowToggle()
+} right: {
+  RulesPanel(count: 4) {
+    Text("Top edge").bold()
+    Text("⚠ Width is 50").foregroundStyle(.red).padding(5).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.red).cornerRadius(3)
+    Text("⚠ Left half is 30").foregroundStyle(.red).padding(5).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.red).cornerRadius(3)
+    Text("⚠ Right half is 30").foregroundStyle(.red).padding(5).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.red).cornerRadius(3)
+    RuleRow(glyph: "—", rule: "Top edge is horizontal")
+  }
+} history: {
+  Step(label: "Sketch: box base", state: "active"); RollbackBar()
+} status: {
+  Label("Two rules disagree").foregroundStyle(.red)
+}
```
