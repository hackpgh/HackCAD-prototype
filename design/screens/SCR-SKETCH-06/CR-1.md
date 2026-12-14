---
id: SCR-SKETCH-06.CR-1
target: SCR-SKETCH-06
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 2f4bc8d71392
to: dd48c7ad59e7
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/board.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 144 92" width="144" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="144" height="92" fill="#ffffff"/><path d="M26 16H118a8 8 0 0 1 8 8V68a8 8 0 0 1 -8 8H26a8 8 0 0 1 -8 -8V24a8 8 0 0 1 8 -8z" stroke="#1b1f23" stroke-width="1.8" fill="none" stroke-linejoin="round"/><circle cx="28" cy="26" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="28" cy="66" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="116" cy="26" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="116" cy="66" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M165.8 170h572.4a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 31.799999999999997v166.95a79.5 79.5 0 0 1 -79.5 79.5h-477.0a79.5 79.5 0 0 1 -79.5 -79.5v-166.95a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 -31.799999999999997z" stroke="#6b7278" stroke-width="1.4" fill="#9cc3ee" stroke-linejoin="round"/><path d="M319.5 217.7h265.0v164.29999999999998h-265.0z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><path d="M205.55 238.9h42.4v42.4h42.4v42.4h-42.4v42.4h-42.4v-42.4h-42.4v-42.4h42.4z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><circle cx="676" cy="261" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="718" cy="303" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="676" cy="345" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="634" cy="303" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><path d="M602 229h148v148h-148z" stroke="#1f6fd0" stroke-width="1.6" fill="none" stroke-linejoin="round" stroke-dasharray="6 3"/><circle cx="602" cy="229" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="750" cy="229" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="602" cy="377" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="750" cy="377" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><path d="M660 303h32M676 287v32" stroke="#1f6fd0" stroke-width="2.5" fill="none" stroke-linejoin="round"/><path d="M652 303L661.0 306.6L661.0 299.4z" fill="#1f6fd0"/><path d="M700 303L691.0 299.4L691.0 306.6z" fill="#1f6fd0"/><path d="M676 279L679.6 288.0L672.4 288.0z" fill="#1f6fd0"/><path d="M676 327L672.4 318.0L679.6 318.0z" fill="#1f6fd0"/><rect x="616.0" y="195" width="120.0" height="22" rx="11" fill="#eef5ff" stroke="#1f6fd0" stroke-dasharray="4 2"/><text x="676" y="210.5" text-anchor="middle" fill="#1f6fd0" font-size="13">Button grid 2×2</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/grid.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 144 92" width="144" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="144" height="92" fill="#ffffff"/><circle cx="72" cy="21" r="11" stroke="#1b1f23" stroke-width="1.8" fill="none"/><circle cx="97" cy="46" r="11" stroke="#1b1f23" stroke-width="1.8" fill="none"/><circle cx="72" cy="71" r="11" stroke="#1b1f23" stroke-width="1.8" fill="none"/><circle cx="47" cy="46" r="11" stroke="#1b1f23" stroke-width="1.8" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/holes.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 144 92" width="144" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="144" height="92" fill="#ffffff"/><path d="M20 16H124V76H20z" stroke="#1b1f23" stroke-width="1.8" fill="none" stroke-linejoin="round"/><circle cx="36" cy="30" r="5" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="36" cy="62" r="5" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="108" cy="30" r="5" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="108" cy="62" r="5" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="72" cy="46" r="14" stroke="#1b1f23" stroke-width="1.8" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,60 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "pocket arcade — HackCAD", id: "SCR-SKETCH-06", device: .wide)
+
+SketchWindow() tools: {
+  ModelTools()
+} left: {
+  HStack(spacing: 6) { Label("Model tree"); Spacer(); Callout(1) }
+  TabWidget(selection: "Sketches") {
+    Tab("Parts") { Label("") }
+    Tab("Sketches") {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 4) {
+          VStack(alignment: .leading, spacing: 4) {
+            HStack(spacing: 4) { ComboBox(items: ["Part"], currentText: "Part").frame(width: 76); ComboBox(items: ["Tag"], currentText: "Tag").frame(width: 76) }
+            HStack(spacing: 0) { PushButton("Used").frame(width: 78); PushButton("Not used").frame(width: 78) }
+          }
+          .id("E2")
+          Callout(2)
+        }
+        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true) {
+          HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Use here ▸ Copy").frame(width: 130); PushButton("Use here ▸ Linked", checked: true).frame(width: 130) }.id("E5"); Callout(5); Spacer() }
+        }
+        HStack(spacing: 4) { SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times").id("E3"); Callout(3) }
+        SketchCard(picture: "SCR-SKETCH-06/board.svg", name: "Board outline", part: "Main board", used: "Used 2 times")
+        SketchCard(picture: "SCR-SKETCH-06/holes.svg", name: "Speaker holes", part: "Case", used: "Not used")
+        Spacer()
+      }
+    }
+  }
+  .frame(maxHeight: .infinity).id("E1")
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
+} viewport: {
+  CanvasStage(picture: "SCR-SKETCH-06/canvas.svg") {
+    HStack(spacing: 6) {
+      HStack(spacing: 4) { PushButton("Rotate 90°"); PushButton("Mirror"); PushButton("OK", default: true) }.padding(5).background(.surface).border(.separator).cornerRadius(3)
+      Callout(6)
+    }
+    .position(x: 690, y: 412)
+    Area(width: 240, height: 250).position(x: 690, y: 305).id("E6")
+    OtherState(caption: "The selected card with a sketch open", width: 250) {
+      SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true) {
+        HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Add to this sketch").frame(width: 130); PushButton("Show as reference").frame(width: 130) }.id("E4"); Callout(4); Spacer() }
+      }
+    }
+    .position(x: 150, y: 586)
+  }
+} hint: {
+  Label("")
+} right: {
+  Label("Properties").bold()
+  Label("Select something to see its settings").foregroundStyle(.secondary)
+  Spacer()
+} history: {
+  Step(label: "Case shell"); Step(label: "Case openings"); Step(label: "Fillet 1"); RollbackBar()
+} status: {
+  Label("Nothing selected")
+}
--- /dev/null
+++ b/openings.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 144 92" width="144" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="144" height="92" fill="#ffffff"/><path d="M22 14H122a8 8 0 0 1 8 8V62a16 16 0 0 1 -16 16H30a16 16 0 0 1 -16 -16V22a8 8 0 0 1 8 -8zM48 24h48v34h-48zM22 40h14v14h-14z" stroke="#1b1f23" stroke-width="1.8" fill="none" stroke-linejoin="round"/><circle cx="112" cy="35" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="121" cy="44" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="112" cy="53" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/><circle cx="103" cy="44" r="4" stroke="#1b1f23" stroke-width="1.6" fill="none"/></svg>
\ No newline at end of file
```
