---
id: SCR-MODEL-14.CR-1
target: SCR-MODEL-14
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 3cc9fd397411
to: 6d7344bc5e4d
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/art.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 330 130" width="330" height="130" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="330" height="130" fill="#f7f8fa"/><path d="M30 14L300 14L300 116L30 116z" fill="#d4d9de" stroke="#6b7278"/><path d="M165 74L150 50L120 34L84 38L96 50L88 58L104 64L98 74L120 76L140 88z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6"/><path d="M165 74L180 50L210 34L246 38L234 50L242 58L226 64L232 74L206 78z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6"/><path d="M206 78L190 88" fill="none" stroke="#d92d20" stroke-width="2.6" stroke-dasharray="4 3"/><path d="M222 87L231 103.2L213 103.2z" fill="#d92d20" stroke="#fff" stroke-width="1.2"/><text x="222" y="101.6" font-size="11.700000000000001" fill="#fff" text-anchor="middle" font-weight="700">!</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,97 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "Text, artwork and scales", id: "SCR-MODEL-14", device: .fit, chrome: "none")
+
+WindowWithStates(title: "router-table-top — HackCAD") window: {
+  AppWindow(type: "Woodworking", selected: "Top face", hint: "Pick the bit opening to set zero · rules run toward the fence") tools: {
+    ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole")
+    ToolButton("Engrave", checked: true)
+    ToolButton("Pattern"); ToolButton("Insert part")
+  } left: {
+    LeftPanel(shelves: ["Lumber", "Sheet goods", "Hardware"]) {
+      TreeWidgetItem("Table top", expanded: true) {
+        TreeWidgetItem("Top board") { ProcessChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Pocket: slots"); TreeWidgetItem("Hole: opening"); TreeWidgetItem("Holes: screws")
+      }
+    }
+  } viewport: {
+    Viewport(picture: "SCR-MODEL-14/viewport.svg", cube: "shared/cube-top.svg")
+  } right: {
+    Label("Engrave").bold().padding(.horizontal, 6)
+    VBoxLayout(spacing: 10) {
+      FormLayout {
+        FormRow("Source:") { ComboBox(items: ["Text", "Drawing file", "Sketch", "Scale"], currentText: "Scale"); Callout(1) }.id("E1")
+        FormRow("Preset:") { ComboBox(items: ["Fence scale"], currentText: "Fence scale"); Callout(7) }.id("E7")
+      }
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Length:") { LineEdit("7 1/2 in") }
+          FormRow("Tick every:") { LineEdit("1/4 in") }
+          FormRow("Number every:") { LineEdit("1 in") }
+          FormRow("Zero point:") { LineEdit("Bit opening") }
+          FormRow("Direction:") { ComboBox(items: ["Front to back"], currentText: "Front to back") }
+        }
+        .id("E6")
+        Callout(6)
+      }
+      HBoxLayout(spacing: 6) { CheckBox("Left-right rule").id("E8"); Callout(8); Spacer() }
+      HStack(spacing: 6) {
+        VStack(alignment: .leading, spacing: 7) {
+          Text("Result:")
+          SegmentedControl(items: ["Emboss (raise)", "Engrave (sink)"], selection: "Engrave (sink)")
+          FormLayout { FormRow("Depth:") { LineEdit("0.02 in").state(.focused) } }
+        }
+        .id("E4")
+        Callout(4)
+      }
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Position:") { LineEdit("On the bit opening") }
+          FormRow("Angle:") { LineEdit("0°") }
+        }
+        .id("E5")
+        Callout(5)
+      }
+      Spacer()
+      OkCancel()
+    }
+    .padding(6).frame(maxHeight: .infinity)
+  } history: {
+    Step(label: "Stock: MDF"); Step(label: "Cut: Table top"); Step(label: "Sketch 1"); Step(label: "Pocket: slots"); Step(label: "Hole: opening"); Step(label: "Holes: screws"); Step(label: "Engrave 1 · preview", state: "active")
+    RollbackBar()
+  }
+} states: {
+  StatePanel(caption: "Source Text, on the flying toaster", width: 690) {
+    HStack(alignment: .top, spacing: 14) {
+      Image("SCR-MODEL-14/text.svg").resizable().frame(width: 330, height: 130)
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Text:") { LineEdit("TOAST").state(.focused) }
+          FormRow("Font:") { ComboBox(items: ["Inter Bold"], currentText: "Inter Bold") }
+          FormRow("Height:") { LineEdit("12 mm") }
+        }
+        .id("E2")
+        Callout(2)
+      }
+      .frame(width: 310)
+    }
+  }
+  StatePanel(caption: "Source a drawing file, after it is dropped on a face", width: 690) {
+    HStack(alignment: .top, spacing: 14) {
+      Image("SCR-MODEL-14/art.svg").resizable().frame(width: 330, height: 130)
+      VStack(alignment: .leading, spacing: 10) {
+        FormLayout {
+          FormRow("Drawing file:") { LineEdit("wings.svg", clearButtonEnabled: true) }
+          FormRow("Width:") { LineEdit("60 mm"); Callout(3) }.id("E3")
+        }
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 6) { Text("14 closed outlines · 2 open"); PushButton("Show"); Callout(9) }
+          PushButton("Close gaps under 0.01 mm")
+        }
+        .id("E9")
+      }
+      .frame(width: 310)
+    }
+  }
+}
--- /dev/null
+++ b/text.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 330 130" width="330" height="130" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="330" height="130" fill="#f7f8fa"/><path d="M87.2 72.6L242.8 123.8L242.8 63.4L87.2 12.2z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M87.2 72.6L242.8 123.8M242.8 63.4L87.2 12.2M87.2 72.6L87.2 12.2M242.8 123.8L242.8 63.4" fill="none" stroke="#6b7278"/><path d="M242.8 123.8L253.7 116.5L253.7 56.1L242.8 63.4z" fill="#969a9d" stroke="#969a9d"/><path d="M242.8 123.8L253.7 116.5M253.7 56.1L242.8 63.4M242.8 123.8L242.8 63.4M253.7 116.5L253.7 56.1" fill="none" stroke="#6b7278"/><path d="M87.2 12.2L242.8 63.4L253.7 56.1L98.1 4.9z" fill="#d3d8dd" stroke="#6b7278"/><text transform="matrix(1 0.329 0 1 165 79.7)" font-size="28" font-weight="700" text-anchor="middle" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4" letter-spacing="3">TOAST</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M92 70L812 70L812 610L92 610z" fill="#d8cdb8" stroke="#6b7278"/><path d="M167 70L197 70L197 610L167 610z" fill="#a09888" stroke="#6b7278"/><path d="M707 70L737 70L737 610L707 610z" fill="#a09888" stroke="#6b7278"/><circle cx="452" cy="430" r="22" fill="#59616a" stroke="#1f6fd0" stroke-width="3"/><circle cx="519.2" cy="483" r="5" fill="#59616a"/><circle cx="384.8" cy="483" r="5" fill="#59616a"/><circle cx="384.8" cy="377" r="5" fill="#59616a"/><circle cx="519.2" cy="377" r="5" fill="#59616a"/><path d="M62 280L842 280L842 238L62 238z" fill="#e9defa" stroke="#7b4fc9" stroke-width="1.8" stroke-dasharray="7 4" fill-opacity="0.75"/><rect x="407.4" y="251" width="89.2" height="21" rx="3" fill="#fff"/><text x="452" y="265" font-size="13" fill="#5b35a5" text-anchor="middle">REF · fence</text><path d="M248 430L248 205" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M248 430h22M248 422.5h9M248 415h14M248 407.5h9M248 400h22M248 392.5h9M248 385h14M248 377.5h9M248 370h22M248 362.5h9M248 355h14M248 347.5h9M248 340h22M248 332.5h9M248 325h14M248 317.5h9M248 310h22M248 302.5h9M248 295h14M248 287.5h9M248 280h22M248 272.5h9M248 265h14M248 257.5h9M248 250h22M248 242.5h9M248 235h14M248 227.5h9M248 220h22M248 212.5h9M248 205h14" stroke="#1f6fd0" stroke-width="1.5"/><text x="234" y="435" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">0</text><text x="234" y="405" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">1</text><text x="234" y="375" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">2</text><text x="234" y="345" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">3</text><text x="234" y="315" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">4</text><text x="234" y="285" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">5</text><text x="234" y="255" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">6</text><text x="234" y="225" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">7</text><path d="M656 430L656 205" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M656 430h-22M656 422.5h-9M656 415h-14M656 407.5h-9M656 400h-22M656 392.5h-9M656 385h-14M656 377.5h-9M656 370h-22M656 362.5h-9M656 355h-14M656 347.5h-9M656 340h-22M656 332.5h-9M656 325h-14M656 317.5h-9M656 310h-22M656 302.5h-9M656 295h-14M656 287.5h-9M656 280h-22M656 272.5h-9M656 265h-14M656 257.5h-9M656 250h-22M656 242.5h-9M656 235h-14M656 227.5h-9M656 220h-22M656 212.5h-9M656 205h-14" stroke="#1f6fd0" stroke-width="1.5"/><text x="670" y="435" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">0</text><text x="670" y="405" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">1</text><text x="670" y="375" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">2</text><text x="670" y="345" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">3</text><text x="670" y="315" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">4</text><text x="670" y="285" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">5</text><text x="670" y="255" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">6</text><text x="670" y="225" font-size="15" fill="#1f6fd0" text-anchor="middle" font-weight="700">7</text><path d="M278 430L426 430" fill="none" stroke="#1f6fd0" stroke-width="1.2" stroke-dasharray="5 4"/><path d="M478 430L626 430" fill="none" stroke="#1f6fd0" stroke-width="1.2" stroke-dasharray="5 4"/><rect x="365.3" y="512" width="173.5" height="21" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="452" y="526" font-size="13" fill="#222" text-anchor="middle">Zero at the bit opening</text><text x="452" y="596" font-size="13" fill="#222" text-anchor="middle">Front</text></svg>
\ No newline at end of file
```
