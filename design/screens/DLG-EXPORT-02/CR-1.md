---
id: DLG-EXPORT-02.CR-1
target: DLG-EXPORT-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 09061803fa44
to: 6a799acce9df
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/cut.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 30 12" width="30" height="12" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="30" height="12" fill="#ffffff"/><path d="M2 6L28 6" stroke="#e8590c" stroke-width="2.2" fill="none" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/engrave.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 30 12" width="30" height="12" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="30" height="12" fill="#ffffff"/><path d="M2 6L28 6" stroke="#1b2f5e" stroke-width="2.2" fill="none" stroke-dasharray="2 3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/kerf.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 30 12" width="30" height="12" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="30" height="12" fill="#ffffff"/><path d="M2 6L28 6" stroke="#6b7278" stroke-width="2.2" fill="none" stroke-dasharray="4 3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,51 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "Cutting file options", id: "DLG-EXPORT-02", device: .fit, chrome: "windows", window: "dialog")
+
+struct Contour: View {
+  var line: String
+  var name: String
+  var now: String
+  var body: some View {
+    HStack(spacing: 8) {
+      Image(line).frame(width: 30, height: 12)
+      Text(name)
+      Spacer()
+      ComboBox(items: ["Cut", "Score", "Engrave", "Leave out"], currentText: now).frame(width: 96)
+    }
+    .padding(.horizontal, 6).padding(.vertical, 3)
+  }
+}
+
+VStack(alignment: .leading, spacing: 14) {
+  HStack(alignment: .top, spacing: 20) {
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Preview").bold(); Callout(4) }
+      Image("DLG-EXPORT-02/preview.svg").resizable().frame(width: 480, height: 308).id("E4")
+      HStack(spacing: 8) { Text("✓ 6 closed · 0 open").foregroundStyle(.green).bold().id("E7"); Callout(7) }
+    }
+    .frame(width: 480)
+    VStack(alignment: .leading, spacing: 10) {
+      FormLayout {
+        FormRow("Format:") { Choice(items: ["DXF", "SVG"], now: "DXF").id("E1"); Callout(1) }
+        FormRow("DXF version:") { Choice(items: ["2000", "R12"], now: "2000").id("E2"); Callout(2) }
+        FormRow("Profile:") { ComboBox(items: ["HackPGH laser", "Plain"], currentText: "HackPGH laser").frame(width: 150).id("E3"); Callout(3) }
+        FormRow("Kerf:") { LineEdit("0.15 mm").frame(width: 80).id("E6"); Image("DLG-EXPORT-02/kerf.svg").frame(width: 30, height: 12); Callout(6) }
+      }
+      HStack(spacing: 8) { Text("Contours").bold(); Callout(5) }
+      VStack(spacing: 0) {
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Outline", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Stop button hole", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Display window", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Speed knob hole", now: "Cut")
+        Contour(line: "DLG-EXPORT-02/score.svg", name: "Speed knob ring", now: "Score")
+        Contour(line: "DLG-EXPORT-02/engrave.svg", name: "Label frame", now: "Engrave")
+      }
+      .background(.surface).border(.separator).id("E5")
+    }
+    .frame(width: 300)
+  }
+  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Open with…"); PushButton("Export", default: true).state(.focused) }.id("E8"); Callout(8) }
+}
+.padding(16).frame(width: 832)
--- /dev/null
+++ b/preview.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 480 308" width="480" height="308" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="480" height="308" fill="#f7f8fa"/><rect x="30" y="34" width="420" height="240" rx="20" fill="#fff" stroke="#e8590c" stroke-width="2" /><rect x="25" y="29" width="430" height="250" rx="25" fill="none" stroke="#6b7278" stroke-width="1" stroke-dasharray="4 3"/><circle cx="120" cy="184" r="44" fill="#eef2f6" stroke="#e8590c" stroke-width="2" /><circle cx="120" cy="184" r="39" fill="none" stroke="#6b7278" stroke-width="1" stroke-dasharray="4 3"/><rect x="220" y="74" width="190" height="70" rx="4" fill="#eef2f6" stroke="#e8590c" stroke-width="2" /><rect x="225" y="79" width="180" height="60" rx="2" fill="none" stroke="#6b7278" stroke-width="1" stroke-dasharray="4 3"/><circle cx="315" cy="209" r="14" fill="#eef2f6" stroke="#e8590c" stroke-width="2" /><circle cx="315" cy="209" r="9.5" fill="none" stroke="#6b7278" stroke-width="1" stroke-dasharray="4 3"/><circle cx="315" cy="209" r="40" fill="none" stroke="#2b9e66" stroke-width="2" stroke-dasharray="9 4"/><rect x="64" y="64" width="112" height="40" rx="5" fill="none" stroke="#1b2f5e" stroke-width="1.8" stroke-dasharray="2 3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/score.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 30 12" width="30" height="12" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="30" height="12" fill="#ffffff"/><path d="M2 6L28 6" stroke="#2b9e66" stroke-width="2.2" fill="none" stroke-dasharray="7 3"/></svg>
\ No newline at end of file
```
