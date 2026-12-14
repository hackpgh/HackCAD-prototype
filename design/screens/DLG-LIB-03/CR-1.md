---
id: DLG-LIB-03.CR-1
target: DLG-LIB-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 7c43420408ef
to: eed376560de1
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
+@Screen(title: "Measure from my plate", id: "DLG-LIB-03", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 14) {
+  HStack(alignment: .top, spacing: 24) {
+    VStack(alignment: .leading, spacing: 12) {
+      HStack(spacing: 8) { Label("Shape:").frame(width: 120); HStack(spacing: 12) { RadioButton("Round", checked: true); RadioButton("Rectangular") }.id("E1"); Callout(1) }
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("1  Diameter:").frame(width: 120); LineEdit("6 in").frame(width: 130) }.id("E2"); Callout(2) }
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("2  Thickness:").frame(width: 120); LineEdit("1/4 in").frame(width: 130) }.id("E3"); Callout(3) }
+      HStack(spacing: 8) { Text("Holes").bold(); Callout(4) }
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Label("Number:").frame(width: 120); SpinBox(value: 4).frame(width: 130) }
+        HStack(spacing: 8) { Label("3  Hole size:").frame(width: 120); LineEdit("3/16 in").frame(width: 130) }
+        HStack(spacing: 8) { Label("4  Bolt circle:").frame(width: 120); LineEdit("5 1/2 in").state(.focused).frame(width: 130) }
+        HStack(spacing: 8) { Label("").frame(width: 120); CheckBox("Edge to edge") }
+        Text("Measure from edge to edge of opposite holes").font(.caption).foregroundStyle(.secondary)
+      }
+      .id("E4")
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("5  Centre opening:").frame(width: 120); LineEdit("1 1/4 in").frame(width: 130) }.id("E5"); Callout(5) }
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("Name:").frame(width: 120); LineEdit("My router plate").frame(width: 170) }.id("E6"); Callout(6) }
+    }
+    .frame(width: 340)
+    HStack(alignment: .top, spacing: 8) { Image("DLG-LIB-03/plate.svg").resizable().frame(width: 400, height: 336).border(.separator).id("E7"); Callout(7) }
+  }
+  HStack(spacing: 8) { Spacer(); PushButton("Save", default: true) }
+}
+.padding(16).frame(width: 830)
--- /dev/null
+++ b/plate.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 400 336" width="400" height="336" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="400" height="336" fill="#f1f3f5"/><circle cx="190" cy="168" r="120" fill="#d4d9de" stroke="#6b7278" stroke-width="1.5"/><circle cx="190" cy="168" r="110" fill="none" stroke="#6b7278" stroke-dasharray="10 3 2 3"/><circle cx="190" cy="168" r="25" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.5"/><circle cx="267.8" cy="245.8" r="5" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.5"/><circle cx="112.2" cy="245.8" r="5" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.5"/><circle cx="112.2" cy="90.2" r="5" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.5"/><circle cx="267.8" cy="90.2" r="5" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.5"/><path d="M112.2 90.2L267.8 245.8" stroke="#1f6fd0" stroke-width="3"/><g stroke="#444" fill="none"><path d="M70 168v154M310 168v154M70 314h240"/></g><rect x="352" y="48" width="10" height="240" fill="#d4d9de" stroke="#6b7278" stroke-width="1.5"/><path d="M332 34h20M382 34h-20M352 28v18M362 28v18" stroke="#444"/><circle cx="190" cy="314" r="11" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><text x="190" y="318" text-anchor="middle" fill="#1f6fd0" font-weight="600">1</text><circle cx="357" cy="14" r="11" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><text x="357" y="18" text-anchor="middle" fill="#1f6fd0" font-weight="600">2</text><circle cx="190" cy="102" r="11" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.8"/><text x="190" y="106" text-anchor="middle" fill="#fff" font-weight="600">4</text><circle cx="318" cy="66" r="11" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><text x="318" y="70" text-anchor="middle" fill="#1f6fd0" font-weight="600">3</text><path d="M308 72L274 87" stroke="#1f6fd0"/><circle cx="144" cy="204" r="11" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><text x="144" y="208" text-anchor="middle" fill="#1f6fd0" font-weight="600">5</text><path d="M153 197L169 183" stroke="#1f6fd0"/><path d="M186 111L158 132" stroke="#1f6fd0"/></svg>
\ No newline at end of file
```
