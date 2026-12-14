---
id: DLG-MODEL-01.CR-1
target: DLG-MODEL-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 788fa874591b
to: 136a6bd4e842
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
+import "hackcad/model"
+@Screen(title: "Error coach for a step", id: "DLG-MODEL-01", device: .fit, chrome: "none")
+
+WindowWithStates(title: "parts-tray — HackCAD") window: {
+  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Fillet 2", hint: "") tools: {
+    ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert")
+  } left: {
+    LeftPanel {
+      TreeWidgetItem("⚠ Tray", expanded: true) {
+        TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
+        TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
+      }
+    }
+  } viewport: {
+    ViewBanner(kind: "red") {
+      Text("⚠").foregroundStyle(.red)
+      Text("Showing the last good model · Fillet 2 needs attention").bold()
+      PushButton("Fix")
+      Spacer()
+    }
+    ZStack(alignment: .bottomLeading) {
+      ModelView(picture: "DLG-MODEL-01/viewport.svg", cube: "shared/cube-iso.svg", height: 648).id("E8")
+      VStack { FloatCard(width: 480) {
+        HStack(spacing: 8) { Text("⚠ Fillet 2 could not be built").font(.headline).foregroundStyle(.red); Spacer() }
+        Text("The edge this step rounds is gone after Sketch 1 changed.")
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 8) { Text("Edge between Top face and Side 3 · was made by Extrude 1").bold(); Spacer() }
+          HStack(spacing: 8) { PushButton("Use this one", default: true); PushButton("Pick another"); Callout(7); Spacer() }
+        }
+        .padding(8).background(.orange.opacity(0.15)).border(.orange).cornerRadius(3).id("E7")
+        HStack(spacing: 8) { PushButton("Edit"); PushButton("Suppress"); Spacer(); Link("Undo last change", destination: "#") }
+      }
+      }.padding(.leading, 140).padding(.bottom, 8)
+    }
+  } right: {
+    ToolPanel(title: "Properties") fields: { Text("Select something to see its settings").foregroundStyle(.secondary) } buttons: { Label("") }
+  } history: {
+    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Fillet 2", state: "failed"); Link("Fix", destination: "#")
+    Text("Shell 1").foregroundStyle(.secondary).padding(.horizontal, 6); Text("Hole 1").foregroundStyle(.secondary).padding(.horizontal, 6)
+    RollbackBar()
+  }
+} states: {
+  StatePanel(caption: "The card when a value works", width: 470) {
+    HStack(spacing: 8) { Text("⚠ Fillet 2 could not be built").font(.headline).foregroundStyle(.red).id("E1"); Callout(1) }
+    HStack(spacing: 8) { Text("The radius 5 mm is larger than the 3 mm wall beside this edge.").id("E2"); Callout(2) }
+    HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3"); Callout(3); PushButton("Edit").id("E4"); Callout(4); PushButton("Suppress").id("E5"); Callout(5) }
+    HStack(spacing: 8) { Link("Undo last change", destination: "#").id("E6"); Callout(6) }
+  }
+  StatePanel(caption: "The card after a likely match", width: 470) {
+    HStack(spacing: 8) { Image(systemName: "exclamationmark.circle").foregroundStyle(.orange); Text("Check Fillet 2").font(.headline) }
+    Text("One edge was matched by likeness after Sketch 1 changed")
+    HStack(spacing: 8) { HStack(spacing: 8) { PushButton("Looks right", default: true); PushButton("Pick another") }.id("E9"); Callout(9) }
+  }
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 648" width="904" height="648" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="648" fill="#f7f8fa"/><path d="M523.2 223.2L179.1 110.1L316.8 17.8L660.9 130.9z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M523.2 223.2L179.1 110.1M316.8 17.8L660.9 130.9M523.2 223.2L660.9 130.9M179.1 110.1L316.8 17.8" fill="none" stroke="#6b7278"/><path d="M523.2 382.2L523.2 223.2L660.9 130.9L660.9 289.9z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M523.2 382.2L523.2 223.2M660.9 130.9L660.9 289.9M523.2 382.2L660.9 289.9M523.2 223.2L660.9 130.9" fill="none" stroke="#6b7278"/><path d="M179.1 269.1L523.2 382.2L523.2 223.2L179.1 110.1z" fill="#93b8e0" stroke="#6b7278"/><path d="M179.1 110.1L523.2 223.2L660.9 130.9L316.8 17.8z" fill="#b5d2f2" stroke="#6b7278"/><path d="M474 207.1L611.7 114.8" fill="none" stroke="#7d8286" stroke-width="2" stroke-dasharray="3 5"/><path d="M523.2 223.2L660.9 130.9" fill="none" stroke="#f0a30a" stroke-width="6"/><path d="M542.9 160.9L592 177.1" fill="none" stroke="#b7791f" stroke-width="2" stroke-dasharray="6 4"/><path d="M626.4 154L646.4 114" fill="none" stroke="#b7791f" stroke-width="1.4"/><rect x="626.4" y="94" width="236.6" height="21" rx="3" fill="#fff" stroke="#b7791f" stroke-width="1.4"/><text x="632.4" y="108" font-size="13" fill="#222" text-anchor="start">Edge between Top face and Side 4</text><circle cx="608.4" cy="104" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="608.4" y="108.5" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">8</text></svg>
\ No newline at end of file
```
