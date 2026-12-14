---
id: DLG-WOOD-02.CR-1
target: DLG-WOOD-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 7e358bc1d8be
to: 1faa95f7cbf3
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,28 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "Turning template", id: "DLG-WOOD-02", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(spacing: 14) {
+  HStack(spacing: 10) {
+    Label("Scale"); Text("1:1").bold().id("E1"); Callout(1)
+    Spacer()
+    HStack(spacing: 8) { Label("Paper"); ComboBox(items: ["Letter, tiled", "Tabloid, tiled"], currentText: "Letter, tiled").frame(width: 150); Text("2 pages") }.id("E2"); Callout(2)
+    Spacer()
+  }
+  HStack(alignment: .top, spacing: 16) {
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Page preview").bold(); Callout(4) }
+      Image("DLG-WOOD-02/preview.svg").frame(width: 640, height: 268).border(.separator).id("E4")
+    }
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Stations").bold(); Callout(3) }
+      TableWidget(columns: ["Station", "From the top", "Diameter"],
+                  rows: [["Square ends", "5 in", "square"], ["Bead", "6 in", "Ø2"], ["Cove", "7 1/2 in", "Ø1 1/2"], ["Taper top", "8 1/2 in", "Ø1 7/8"], ["Ankle", "17 1/2 in", "Ø1 1/8"]])
+        .id("E3")
+    }
+    .frame(width: 270)
+  }
+  HBoxLayout(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Save PDF"); PushButton("Print", default: true) }.id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 960)
--- /dev/null
+++ b/preview.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 268" width="640" height="268" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="640" height="268" fill="#e9ecef"/><rect x="13" y="31" width="297" height="229.5" fill="#c9ced4"/><rect x="10" y="28" width="297" height="229.5" fill="#fff" stroke="#9aa1a8"/><text x="158.5" y="20" text-anchor="middle" fill="#222" >Page 1</text><rect x="333" y="31" width="297" height="229.5" fill="#c9ced4"/><rect x="330" y="28" width="297" height="229.5" fill="#fff" stroke="#9aa1a8"/><text x="478.5" y="20" text-anchor="middle" fill="#222" >Page 2</text><path d="M28.9 79.6L163.9 79.6L172 87L180.1 85.2L190.9 83L201.7 85.2L209.8 87L220.6 88.9L231.4 89.8L242.2 88.9L258.4 84.7L293.5 86.2L293.5 133.8L258.4 135.3L242.2 131.1L231.4 130.2L220.6 131.1L209.8 132.9L201.7 134.8L190.9 137L180.1 134.8L172 132.9L163.9 140.4L28.9 140.4z" fill="#f3ead6" stroke="#222" stroke-width="1.5"/><path d="M22.9 110L299.5 110" fill="none" stroke="#444" stroke-dasharray="12 3 3 3"/><path d="M343.5 85.6L564.9 94.8L568.9 91.4L585.1 91.4L585.1 128.6L568.9 128.6L564.9 125.2L343.5 134.4z" fill="#f3ead6" stroke="#222" stroke-width="1.5"/><path d="M337.5 110L591.1 110" fill="none" stroke="#444" stroke-dasharray="12 3 3 3"/><path d="M163.9 66L163.9 158" fill="none" stroke="#1f6fd0" stroke-dasharray="4 3"/><text font-size="11" x="163.9" y="60" text-anchor="middle" fill="#222" >5</text><path d="M190.9 66L190.9 158" fill="none" stroke="#1f6fd0" stroke-dasharray="4 3"/><text font-size="11" x="190.9" y="172" text-anchor="middle" fill="#222" >6</text><path d="M231.4 66L231.4 158" fill="none" stroke="#1f6fd0" stroke-dasharray="4 3"/><text font-size="11" x="231.4" y="172" text-anchor="middle" fill="#222" >7 1/2</text><path d="M258.4 66L258.4 158" fill="none" stroke="#1f6fd0" stroke-dasharray="4 3"/><text font-size="11" x="258.4" y="60" text-anchor="middle" fill="#222" >8 1/2</text><path d="M564.9 66L564.9 158" fill="none" stroke="#1f6fd0" stroke-dasharray="4 3"/><text font-size="11" x="564.9" y="60" text-anchor="middle" fill="#222" >17 1/2</text><path d="M293.5 30L293.5 255.5" fill="none" stroke="#666" stroke-dasharray="7 4"/><path d="M287.5 40h12M293.5 34v12M287.5 245h12M293.5 239v12" stroke="#222" stroke-width="1.5"/><path d="M351.6 30L351.6 255.5" fill="none" stroke="#666" stroke-dasharray="7 4"/><path d="M345.6 40h12M351.6 34v12M345.6 245h12M351.6 239v12" stroke="#222" stroke-width="1.5"/><text font-size="11" x="279" y="232" text-anchor="end" fill="#222" >tape here</text><text font-size="11" x="362" y="232" text-anchor="start" fill="#222" >tape here</text><rect x="30" y="200" width="27" height="27" fill="none" stroke="#222" stroke-width="1.5"/><text x="64" y="218" text-anchor="start" fill="#222" >1 in check square</text></svg>
\ No newline at end of file
```
