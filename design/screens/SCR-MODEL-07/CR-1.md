---
id: SCR-MODEL-07.CR-1
target: SCR-MODEL-07
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 4a7cb017cf51
to: 694a5e965ed6
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/draft.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 340 230" width="340" height="230" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="340" height="230" fill="#f7f8fa"/><path d="M199.4 120.2L80.7 81.1L130.6 47.7L249.3 86.7z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M199.4 120.2L80.7 81.1M130.6 47.7L249.3 86.7M199.4 120.2L249.3 86.7M80.7 81.1L130.6 47.7" fill="none" stroke="#6b7278"/><path d="M211.3 216.2L199.4 120.2L249.3 86.7L261.2 182.8z" fill="#9ca0a4" stroke="#9ca0a4"/><path d="M211.3 216.2L199.4 120.2M249.3 86.7L261.2 182.8M211.3 216.2L261.2 182.8M199.4 120.2L249.3 86.7" fill="none" stroke="#6b7278"/><path d="M68.8 169.4L211.3 216.2L199.4 120.2L80.7 81.1z" fill="#c8cdd1" stroke="#6b7278"/><path d="M211.3 216.2L261.2 182.8L249.3 86.7L199.4 120.2z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2"/><path d="M211.3 216.2L211.3 124.1" fill="none" stroke="#1f6fd0" stroke-width="1.4" stroke-dasharray="5 4"/><rect x="222.3" y="112.1" width="26" height="21" rx="3" fill="#fff"/><text x="235.3" y="126.1" font-size="13" fill="#222" text-anchor="middle">2°</text><path d="M165 83.9L165 41.6" fill="none" stroke="#1f6fd0" stroke-width="4"/><path d="M165 27.6L172.7 41.6L157.3 41.6z" fill="#1f6fd0"/><circle cx="191" cy="35.6" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="191" y="40.1" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">8</text><circle cx="274.5" cy="154.9" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="274.5" y="159.4" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">6</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,60 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "Shell and Draft", id: "SCR-MODEL-07", device: .fit, chrome: "none")
+
+WindowWithStates(title: "flying-toaster — HackCAD") window: {
+  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "1 face selected", hint: "Click the faces to leave open") tools: {
+    PrintTools(active: "Shell")
+  } left: {
+    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) { TreeWidgetItem("Body") { ProcessChip(process: "print", on: true) }.selected() }
+  } viewport: {
+    Viewport(picture: "SCR-MODEL-07/viewport.svg").id("E5")
+  } right: {
+    Label("Shell").bold().padding(.horizontal, 6)
+    VBoxLayout(spacing: 10) {
+      FormLayout {
+        FormRow("Wall:") { LineEdit("=wall").state(.focused); Callout(1) }.id("E1")
+        FormRow("Faces to open:") { LineEdit("1 face", clearButtonEnabled: true); Callout(2) }.id("E2")
+        FormRow("Side:") { ComboBox(items: ["Inside", "Outside"], currentText: "Inside"); Callout(3) }.id("E3")
+      }
+      VStack(alignment: .leading, spacing: 8) {
+        FormLayout {
+          FormRow("Layers:") { ComboBox(items: ["1", "2: outer + liner"], currentText: "2: outer + liner"); Callout(4) }
+          FormRow("Gap:") { LineEdit("=gap") }
+          FormRow("Liner:") { LineEdit("=liner") }
+          FormRow("Ribs:") { SpinBox(value: 4) }
+        }
+      }
+      .id("E4")
+      Divider()
+      Text("Wall 2 mm · Gap 1.5 mm · Liner 1.2 mm").foregroundStyle(.secondary)
+      Spacer()
+      OkCancel()
+    }
+    .padding(6).frame(maxHeight: .infinity)
+  } history: {
+    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Shell 1 · preview", state: "active")
+    RollbackBar()
+  }
+} states: {
+  StatePanel(caption: "Draft", width: 660) {
+    HStack(alignment: .top, spacing: 14) {
+      Image("SCR-MODEL-07/draft.svg").resizable().frame(width: 340, height: 230).id("E8")
+      VStack(alignment: .leading, spacing: 10) {
+        Label("Draft").bold()
+        FormLayout {
+          FormRow("Faces:") { LineEdit("1 face", clearButtonEnabled: true) }.id("E6")
+          FormRow("Angle:") { LineEdit("2°").state(.focused); Callout(7) }.id("E7")
+          FormRow("Pull direction:") { LineEdit("Top face") }
+        }
+        Spacer()
+        OkCancel()
+      }
+      .frame(width: 280, height: 230)
+    }
+  }
+  StatePanel(caption: "Wall too thick: the ghost is red and the thinnest place is marked", width: 420) {
+    HStack(spacing: 6) { Text("⚠").foregroundStyle(.red); Text("Wall too thick here · Try 2.4 mm").foregroundStyle(.red) }
+  }
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="682" fill="#f7f8fa"/><defs><pattern id="h" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="7" height="7" fill="#d4d9de"/><path d="M0 0V7" stroke="#7d858d" stroke-width="1.6"/></pattern><pattern id="g" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(-45)"><rect width="6" height="6" fill="#9cc3ee"/><path d="M0 0V6" stroke="#3f75b0" stroke-width="1.4"/></pattern></defs><path d="M212 575L212 152.6L213.1 138.6L216.4 124.9L221.8 111.9L229.1 99.9L238.2 89.2L248.9 80.1L260.9 72.8L273.9 67.4L287.6 64.1L301.6 63L602.4 63L616.4 64.1L630.1 67.4L643.1 72.8L655.1 80.1L665.8 89.2L674.9 99.9L682.2 111.9L687.6 124.9L690.9 138.6L692 152.6L692 575L679.2 575L679.2 152.6L678.3 140.6L675.4 128.9L670.8 117.7L664.5 107.5L656.7 98.3L647.5 90.5L637.3 84.2L626.1 79.6L614.4 76.7L602.4 75.8L301.6 75.8L289.6 76.7L277.9 79.6L266.7 84.2L256.5 90.5L247.3 98.3L239.5 107.5L233.2 117.7L228.6 128.9L225.7 140.6L224.8 152.6L224.8 575z" fill="url(#h)" stroke="#6b7278"/><path d="M234.4 575L234.4 152.6L235.2 142.1L237.7 131.8L241.7 122.1L247.2 113.1L254.1 105.1L262.1 98.2L271.1 92.7L280.8 88.7L291.1 86.2L301.6 85.4L602.4 85.4L612.9 86.2L623.2 88.7L632.9 92.7L641.9 98.2L649.9 105.1L656.8 113.1L662.3 122.1L666.3 131.8L668.8 142.1L669.6 152.6L669.6 575L661.9 575L661.9 152.6L661.2 143.3L659 134.2L655.4 125.6L650.6 117.6L644.5 110.5L637.4 104.4L629.4 99.6L620.8 96L611.7 93.8L602.4 93.1L301.6 93.1L292.3 93.8L283.2 96L274.6 99.6L266.6 104.4L259.5 110.5L253.4 117.6L248.6 125.6L245 134.2L242.8 143.3L242.1 152.6L242.1 575z" fill="url(#g)" stroke="#6b7278"/><path d="M320.8 75.8L333.6 75.8L333.6 85.4L320.8 85.4z" fill="#d4d9de" stroke="#6b7278"/><path d="M397.6 75.8L410.4 75.8L410.4 85.4L397.6 85.4z" fill="#d4d9de" stroke="#6b7278"/><path d="M493.6 75.8L506.4 75.8L506.4 85.4L493.6 85.4z" fill="#d4d9de" stroke="#6b7278"/><path d="M570.4 75.8L583.2 75.8L583.2 85.4L570.4 85.4z" fill="#d4d9de" stroke="#6b7278"/><path d="M685.6 293.4L760 242.2" fill="none" stroke="#444" stroke-width="1"/><circle cx="685.6" cy="293.4" r="2.6" fill="#222"/><rect x="754" y="233.2" width="68.2" height="21" rx="3" fill="#fff"/><text x="760" y="247.2" font-size="13" fill="#222" text-anchor="start">wall = 2</text><path d="M674.7 344.6L760 344.6" fill="none" stroke="#444" stroke-width="1"/><circle cx="674.7" cy="344.6" r="2.6" fill="#222"/><rect x="754" y="335.6" width="75.2" height="21" rx="3" fill="#fff"/><text x="760" y="349.6" font-size="13" fill="#222" text-anchor="start">gap = 1.5</text><path d="M665.8 395.8L760 447" fill="none" stroke="#444" stroke-width="1"/><circle cx="665.8" cy="395.8" r="2.6" fill="#222"/><rect x="754" y="438" width="89.2" height="21" rx="3" fill="#fff"/><text x="760" y="452" font-size="13" fill="#222" text-anchor="start">liner = 1.2</text><path d="M404 80.9L365.6 24.6" fill="none" stroke="#444" stroke-width="1"/><circle cx="404" cy="80.9" r="2.6" fill="#222"/><rect x="317.5" y="15.6" width="54.1" height="21" rx="3" fill="#fff"/><text x="365.6" y="29.6" font-size="13" fill="#222" text-anchor="end">4 ribs</text><path d="M212 585L692 585" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><rect x="414.4" y="595" width="75.2" height="21" rx="3" fill="#fff"/><text x="452" y="609" font-size="13" fill="#1f6fd0" text-anchor="middle">Open face</text><text x="60" y="40" font-size="13" fill="#222" text-anchor="start" font-weight="700">Section</text><circle cx="36" cy="35" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="36" y="39.5" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">5</text></svg>
\ No newline at end of file
```
