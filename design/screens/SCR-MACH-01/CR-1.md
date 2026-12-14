---
id: SCR-MACH-01.CR-1
target: SCR-MACH-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 83b2d2f5b595
to: c373694aaa33
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/angle.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 40" width="72" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="72" height="40" fill="#f1f3f5"/><g stroke-width="1"><path d="M55.2 32L52.6 33.5L52.6 18.5L55.2 17z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M52.6 33.5L28.3 19.5L28.3 4.5L52.6 18.5z" fill="#b7bfc7" stroke="#6b7278" stroke-width="1.3" /><path d="M30.9 3L55.2 17L52.6 18.5L28.3 4.5z" fill="#eaeef1" stroke="#6b7278" stroke-width="1.3" /><path d="M52.6 33.5L41.3 40L41.3 37L52.6 30.5z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M41.3 40L17.1 26L17.1 23L41.3 37z" fill="#b7bfc7" stroke="#6b7278" stroke-width="1.3" /><path d="M28.3 16.5L52.6 30.5L41.3 37L17.1 23z" fill="#eaeef1" stroke="#6b7278" stroke-width="1.3" /></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/flat.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 40" width="72" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="72" height="40" fill="#f1f3f5"/><g stroke-width="1"><path d="M51.4 30L39.3 37L39.3 34L51.4 27z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M39.3 37L13.3 22L13.3 19L39.3 34z" fill="#b7bfc7" stroke="#6b7278" stroke-width="1.3" /><path d="M25.5 12L51.4 27L39.3 34L13.3 19z" fill="#eaeef1" stroke="#6b7278" stroke-width="1.3" /></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,54 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "camera bracket — HackCAD", id: "SCR-MACH-01", device: .wide)
+
+AppWindow(type: "Machining", selected: "Flat bar 1/4 × 2 in", units: "in · 1/32", hint: "Type the bar's length, then press Enter") tools: {
+  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Fit"); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
+} left: {
+  Label("Model tree")
+  TreeWidget { TreeWidgetItem("Flat bar 1/4 × 2 in") { ProcessChip(process: "CNC", on: true) }.selected() }.frame(height: 60)
+  Label("Library")
+  VStack(alignment: .leading, spacing: 7) {
+    HStack(spacing: 8) { Text("Metal stock").bold(); Callout(1) }
+    LineEdit(placeholderText: "Search sizes").frame(width: 232)
+    LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible()), GridItem(.flexible())], spacing: 5) {
+      PictureButton(picture: "SCR-MACH-01/flat.svg", name: "Flat bar", w: 62, h: 34, width: 74, selected: true)
+      PictureButton(picture: "SCR-MACH-01/plate.svg", name: "Plate", w: 62, h: 34, width: 74)
+      PictureButton(picture: "SCR-MACH-01/round.svg", name: "Round", w: 62, h: 34, width: 74)
+      PictureButton(picture: "SCR-MACH-01/square.svg", name: "Square", w: 62, h: 34, width: 74)
+      PictureButton(picture: "SCR-MACH-01/tube.svg", name: "Tube", w: 62, h: 34, width: 74)
+      PictureButton(picture: "SCR-MACH-01/angle.svg", name: "Angle", w: 62, h: 34, width: 74)
+    }
+    .frame(width: 232).id("E1")
+    HStack(spacing: 8) { Text("Size").bold(); Callout(2) }
+    ListWidget {
+      Text("Inch").bold().padding(.horizontal, 6)
+      ListWidgetItem("1/8 × 1 in"); ListWidgetItem("3/16 × 1 1/2 in"); ListWidgetItem("✓ 1/4 × 2 in").selected(); ListWidgetItem("3/8 × 3 in")
+      Text("Metric").bold().padding(.horizontal, 6)
+      ListWidgetItem("3 × 25 mm"); ListWidgetItem("6 × 50 mm"); ListWidgetItem("10 × 80 mm")
+    }
+    .frame(width: 232).id("E2")
+    HStack(spacing: 8) { Text("Alloy").bold(); Callout(3) }
+    ComboBox(items: ["Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"], currentText: "Aluminium 6061-T6").frame(width: 232).id("E3")
+    HStack(spacing: 8) { Text("Length").bold(); Callout(4) }
+    LineEdit("plate_l + 1/2 in").state(.focused).frame(width: 232).id("E4")
+    Spacer()
+    PushButton("Use this stock").frame(width: 232)
+  }
+  .padding(8).frame(width: 250, maxHeight: .infinity).border(.separator)
+} viewport: {
+  Viewport(picture: "SCR-MACH-01/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    Head(title: "Flat bar 1/4 × 2 in")
+    Label("Aluminium 6061-T6")
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: flat bar · preview", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/plate.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 40" width="72" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="72" height="40" fill="#f1f3f5"/><g stroke-width="1"><path d="M52.2 24L29.7 37L29.7 35L52.2 22z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M29.7 37L8.9 25L8.9 23L29.7 35z" fill="#b7bfc7" stroke="#6b7278" stroke-width="1.3" /><path d="M31.5 10L52.2 22L29.7 35L8.9 23z" fill="#eaeef1" stroke="#6b7278" stroke-width="1.3" /></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/round.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 40" width="72" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="72" height="40" fill="#f1f3f5"/><g stroke-width="1"><path d="M17.1 18L17.4 15.3L41.7 29.3L41.3 32z" fill="#b8c0c8" stroke="#b8c0c8" stroke-width="0.8" /><path d="M17.4 15.3L18.4 12.5L42.6 26.5L41.7 29.3z" fill="#c2c9d0" stroke="#c2c9d0" stroke-width="0.8" /><path d="M18.4 12.5L19.9 9.9L44.2 23.9L42.6 26.5z" fill="#d0d6dc" stroke="#d0d6dc" stroke-width="0.8" /><path d="M19.9 9.9L21.9 7.6L46.1 21.6L44.2 23.9z" fill="#dfe4e8" stroke="#dfe4e8" stroke-width="0.8" /><path d="M21.9 7.6L24 6L48.2 20L46.1 21.6z" fill="#e9edf0" stroke="#e9edf0" stroke-width="0.8" /><path d="M24 6L26.1 5.2L50.4 19.2L48.2 20z" fill="#eaeef1" stroke="#eaeef1" stroke-width="0.8" /><path d="M26.1 5.2L28.1 5.2L52.3 19.2L50.4 19.2z" fill="#eaeef1" stroke="#eaeef1" stroke-width="0.8" /><path d="M18.4 21.9L17.4 20.3L41.7 34.3L42.6 35.9z" fill="#b7bfc7" stroke="#b7bfc7" stroke-width="0.8" /><path d="M17.4 20.3L17.1 18L41.3 32L41.7 34.3z" fill="#b7bfc7" stroke="#b7bfc7" stroke-width="0.8" /><path d="M41.3 32L41.7 29.3L42.6 26.5L44.2 23.9L46.1 21.6L48.2 20L50.4 19.2L52.3 19.2L53.9 20.1L54.8 21.7L55.2 24L54.8 26.7L53.9 29.5L52.3 32.1L50.4 34.4L48.2 36L46.1 36.8L44.2 36.8L42.6 35.9L41.7 34.3z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M17.1 18L17.4 15.3L18.4 12.5L19.9 9.9L21.9 7.6L24 6L26.1 5.2L28.1 5.2L29.6 6.1L52.3 19.2L53.9 20.1L54.8 21.7L55.2 24L54.8 26.7L53.9 29.5L52.3 32.1L50.4 34.4L48.2 36L46.1 36.8L44.2 36.8L42.6 35.9L18.4 21.9L17.4 20.3z" fill="none" stroke="#6b7278" stroke-width="1.3" /><path d="M41.3 32L41.7 29.3L42.6 26.5L44.2 23.9L46.1 21.6L48.2 20L50.4 19.2L52.3 19.2L53.9 20.1L54.8 21.7L55.2 24L54.8 26.7L53.9 29.5L52.3 32.1L50.4 34.4L48.2 36L46.1 36.8L44.2 36.8L42.6 35.9L41.7 34.3z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/square.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 40" width="72" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="72" height="40" fill="#f1f3f5"/><g stroke-width="1"><path d="M53.4 33L43.1 39L43.1 27L53.4 21z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M43.1 39L18.8 25L18.8 13L43.1 27z" fill="#b7bfc7" stroke="#6b7278" stroke-width="1.3" /><path d="M29.2 7L53.4 21L43.1 27L18.8 13z" fill="#eaeef1" stroke="#6b7278" stroke-width="1.3" /></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/tube.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 40" width="72" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="72" height="40" fill="#f1f3f5"/><g stroke-width="1"><path d="M53.4 33L43.1 39L43.1 27L53.4 21z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M43.1 39L18.8 25L18.8 13L43.1 27z" fill="#b7bfc7" stroke="#6b7278" stroke-width="1.3" /><path d="M29.2 7L53.4 21L43.1 27L18.8 13z" fill="#eaeef1" stroke="#6b7278" stroke-width="1.3" /><path d="M51.3 31.8L45.2 35.2L45.2 28.2L51.3 24.8z" fill="#5d666f" stroke="#6b7278" stroke-width="1.3" /></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M420 198L115.2 374" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M458.1 220L153.3 396" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M496.2 242L191.4 418" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M534.3 264L229.5 440" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M572.4 286L267.6 462" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M610.5 308L305.7 484" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M648.6 330L343.8 506" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M686.7 352L381.9 528" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M724.8 374L420 550" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M762.9 396L458.1 572" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M801 418L496.2 594" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M839.1 440L534.3 616" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M420 198L839.1 440" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M381.9 220L801 462" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M343.8 242L762.9 484" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M305.7 264L724.8 506" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M267.6 286L686.7 528" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M229.5 308L648.6 550" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M191.4 330L610.5 572" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M153.3 352L572.4 594" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M115.2 374L534.3 616" stroke="#e3e6ea" stroke-width="1" fill="none" /><path d="M420 330L724.8 506" stroke="#c98a8a" stroke-width="1.4" fill="none" /><path d="M420 330L229.5 440" stroke="#8abf95" stroke-width="1.4" fill="none" /><path d="M420 330L420 198" stroke="#8aa5d8" stroke-width="1.4" fill="none" /><path d="M667.7 473L591.5 517L591.5 506L667.7 462z" fill="#a9cbf2" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3"/><path d="M591.5 517L343.8 374L343.8 363L591.5 506z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3"/><path d="M420 319L667.7 462L591.5 506L343.8 363z" fill="#cfe2f8" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3"/><circle cx="420" cy="319" r="4" fill="#fff" stroke="#1f6fd0" stroke-width="2" /><path d="M320.9 387.2L568.6 530.2" stroke="#444" stroke-width="1.1" fill="none" /><path d="M340 376.2L313.3 391.6" stroke="#444" stroke-width="1.1" fill="none" /><path d="M587.7 519.2L561 534.6" stroke="#444" stroke-width="1.1" fill="none" /><rect x="409.7" y="447.7" width="70.2" height="22.1" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" /><text x="444.8" y="463.4" text-anchor="middle" font-weight="600" fill="#222" >6 1/2 in</text><path d="M686.7 484L610.5 528" stroke="#444" stroke-width="1.1" fill="none" /><path d="M671.5 475.2L694.3 488.4" stroke="#444" stroke-width="1.1" fill="none" /><path d="M595.3 519.2L618.1 532.4" stroke="#444" stroke-width="1.1" fill="none" /><rect x="645.6" y="506.9" width="42.1" height="22.1" rx="3" fill="#fff" stroke="#fff" stroke-width="1.2" /><text x="666.6" y="522.7" text-anchor="middle" fill="#222" >2 in</text><path d="M667.7 462L713.7 402" stroke="#444" stroke-width="1.1" fill="none" /><circle cx="667.7" cy="462" r="2.4" fill="#444" stroke="none" stroke-width="1.3" /><rect x="685.6" y="378.9" width="56.1" height="22.1" rx="3" fill="#fff" stroke="#fff" stroke-width="1.2" /><text x="713.7" y="394.7" text-anchor="middle" fill="#222" >1/4 in</text></svg>
\ No newline at end of file
```
