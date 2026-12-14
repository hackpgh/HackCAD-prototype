---
id: SCR-WOOD-06.CR-1
target: SCR-WOOD-06
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: dd6de433ad5b
to: 39c197a2a3b7
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,45 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-06", device: .wide)
+
+AppWindow(selected: "Fully defined", hint: "D, then a point of the outline, sets a diameter and its station") tools: {
+  ForEach(["Line", "Rectangle", "Circle", "Arc", "Spline", "Project", "Offset", "Trim", "Mirror", "Construction"]) { t in ToolButton(t) }
+  Separator()
+  ToolButton("Dimension"); ToolButton("Constrain ▾")
+  Separator()
+  ToolButton("Turning profile", checked: true)
+  Spacer()
+  PushButton("✓ Finish sketch").border(.green)
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Leg", expanded: true) {
+          WoodChip(process: "cut")
+          TreeWidgetItem("Turning profile").selected()
+        }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  ZStack { ZStack { Viewport(picture: "SCR-WOOD-06/viewport.svg").id("E1") }.frame(maxWidth: .infinity, maxHeight: .infinity).id("E2") }.frame(maxWidth: .infinity, maxHeight: .infinity).id("E3")
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 12) {
+    Text("Turning profile").font(.headline)
+    HStack(spacing: 8) { Text("Keep square above").bold(); Callout(4) }
+    LineEdit("5").state(.focused).id("E4")
+    Text("empty means round all over").foregroundStyle(.secondary)
+    Separator()
+    HStack(spacing: 8) { PushButton("Revolve leg", default: true).id("E5"); Callout(5); Spacer() }
+    Spacer()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: maple"); Step(label: "Leg blank"); Step(label: "Sketch: turning profile", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><g stroke="#e3e7eb"><path d="M133 10v662"/><path d="M166 10v662"/><path d="M199 10v662"/><path d="M232 10v662"/><path d="M265 10v662"/><path d="M298 10v662"/><path d="M331 10v662"/><path d="M364 10v662"/><path d="M397 10v662"/><path d="M430 10v662"/><path d="M463 10v662"/><path d="M496 10v662"/><path d="M529 10v662"/><path d="M562 10v662"/><path d="M595 10v662"/><path d="M628 10v662"/><path d="M661 10v662"/><path d="M694 10v662"/><path d="M727 10v662"/><path d="M760 10v662"/><path d="M133 42h627"/><path d="M133 75h627"/><path d="M133 108h627"/><path d="M133 141h627"/><path d="M133 174h627"/><path d="M133 207h627"/><path d="M133 240h627"/><path d="M133 273h627"/><path d="M133 306h627"/><path d="M133 339h627"/><path d="M133 372h627"/><path d="M133 405h627"/><path d="M133 438h627"/><path d="M133 471h627"/><path d="M133 504h627"/><path d="M133 537h627"/><path d="M133 570h627"/><path d="M133 603h627"/><path d="M133 636h627"/><path d="M133 669h627"/></g><rect x="392.9" y="42" width="74.2" height="602.2" fill="#d8cdb8" fill-opacity=".4" stroke="#b8b2a4"/><path d="M430 42L392.9 42L392.9 207L401.9 216.9L399.6 226.8L397 240L399.6 253.2L401.9 263.1L404.3 276.3L405.2 289.5L404.3 302.7L399.1 322.5L411.4 619.5L407.3 624.4L407.3 644.2L430 644.2z" fill="#1f6fd0" fill-opacity=".14" stroke="#1f6fd0" stroke-opacity=".75" stroke-width="1.6" stroke-dasharray="6 4"/><path d="M430 42L467.1 42L467.1 207L458.1 216.9L460.4 226.8L463 240L460.4 253.2L458.1 263.1L455.7 276.3L454.8 289.5L455.7 302.7L460.9 322.5L448.6 619.5L452.7 624.4L452.7 644.2L430 644.2z" fill="#ffffff" fill-opacity=".85" stroke="#222" stroke-width="2.2" stroke-linejoin="round"/><path d="M430 14V668" stroke="#444" stroke-width="1.4" stroke-dasharray="16 4 3 4"/><circle cx="467.1" cy="207" r="4" fill="#222"/><circle cx="463" cy="240" r="4" fill="#222"/><circle cx="454.8" cy="289.5" r="4" fill="#222"/><circle cx="460.9" cy="322.5" r="4" fill="#222"/><circle cx="448.6" cy="619.5" r="4" fill="#222"/><circle cx="452.7" cy="644.2" r="4" fill="#222"/><path d="M469 240L504 240L526 240" fill="none" stroke="#444"/><rect x="543.1" y="229" width="25.8" height="21" rx="3" fill="#fff" /><text x="556" y="244" text-anchor="middle" fill="#222" >Ø2</text><path d="M460.8 289.5L504 289.5L526 289.5" fill="none" stroke="#444"/><rect x="529.3" y="278.5" width="53.4" height="21" rx="3" fill="#fff" /><text x="556" y="293.5" text-anchor="middle" fill="#222" >Ø1 1/2</text><path d="M466.9 322.5L504 322.5L526 322.5" fill="none" stroke="#444"/><rect x="529.3" y="311.5" width="53.4" height="21" rx="3" fill="#fff" /><text x="556" y="326.5" text-anchor="middle" fill="#222" >Ø1 7/8</text><path d="M454.6 619.5L504 611.5L526 611.5" fill="none" stroke="#444"/><rect x="529.3" y="600.5" width="53.4" height="21" rx="3" fill="#fff" /><text x="556" y="615.5" text-anchor="middle" fill="#222" >Ø1 1/8</text><path d="M458.7 644.2L504 652.2L526 652.2" fill="none" stroke="#444"/><rect x="529.3" y="641.2" width="53.4" height="21" rx="3" fill="#fff" /><text x="556" y="656.2" text-anchor="middle" fill="#222" >Ø1 3/8</text><path d="M363 207L392.9 207" fill="none" stroke="#9aa1a8" stroke-width=".8"/><path d="M368 42L368 207" fill="none" stroke="#444"/><path d="M363 42L373 42" fill="none" stroke="#444"/><path d="M363 207L373 207" fill="none" stroke="#444"/><rect x="358.6" y="113.5" width="18.9" height="21" rx="3" fill="#fff" /><text x="368" y="128.5" text-anchor="middle" fill="#222" >5</text><path d="M319 240L392.9 240" fill="none" stroke="#9aa1a8" stroke-width=".8"/><path d="M324 42L324 240" fill="none" stroke="#444"/><path d="M319 42L329 42" fill="none" stroke="#444"/><path d="M319 240L329 240" fill="none" stroke="#444"/><rect x="314.6" y="130" width="18.9" height="21" rx="3" fill="#fff" /><text x="324" y="145" text-anchor="middle" fill="#222" >6</text><path d="M275 289.5L392.9 289.5" fill="none" stroke="#9aa1a8" stroke-width=".8"/><path d="M280 42L280 289.5" fill="none" stroke="#444"/><path d="M275 42L285 42" fill="none" stroke="#444"/><path d="M275 289.5L285 289.5" fill="none" stroke="#444"/><rect x="256.8" y="154.8" width="46.5" height="21" rx="3" fill="#fff" /><text x="280" y="169.8" text-anchor="middle" fill="#222" >7 1/2</text><path d="M231 322.5L392.9 322.5" fill="none" stroke="#9aa1a8" stroke-width=".8"/><path d="M236 42L236 322.5" fill="none" stroke="#444"/><path d="M231 42L241 42" fill="none" stroke="#444"/><path d="M231 322.5L241 322.5" fill="none" stroke="#444"/><rect x="212.8" y="171.2" width="46.5" height="21" rx="3" fill="#fff" /><text x="236" y="186.2" text-anchor="middle" fill="#222" >8 1/2</text><path d="M187 619.5L392.9 619.5" fill="none" stroke="#9aa1a8" stroke-width=".8"/><path d="M192 42L192 619.5" fill="none" stroke="#444"/><path d="M187 42L197 42" fill="none" stroke="#444"/><path d="M187 619.5L197 619.5" fill="none" stroke="#444"/><rect x="165.3" y="377.5" width="53.4" height="21" rx="3" fill="#fff" /><text x="192" y="392.5" text-anchor="middle" fill="#222" >17 1/2</text><path d="M180 42L392 42" fill="none" stroke="#9aa1a8" stroke-width=".8"/><circle cx="272" cy="447" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="272" y="452" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">2</text><circle cx="606" cy="240" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="606" y="245" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">3</text><circle cx="452" cy="22" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="452" y="27" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">1</text><path d="M410 387L358 437" fill="none" stroke="#1f6fd0"/><rect x="285.5" y="436" width="81" height="21" rx="3" fill="#fff" /><text x="326" y="451" text-anchor="middle" fill="#1f6fd0" >other half</text></svg>
\ No newline at end of file
```
