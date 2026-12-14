---
id: SCR-WOOD-07.CR-1
target: SCR-WOOD-07
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 3054ca52c997
to: 20fa5fd21697
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/bit.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 226 88" width="226" height="88" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="226" height="88" fill="#f1f3f5"/><path d="M22 6h16v26H22z" fill="#d4d9de" stroke="#6b7278"/><path d="M24 32h12v30q-6 4-12 0z" fill="#aab2ba" stroke="#6b7278"/><path d="M25 38l10 6M25 47l10 6" stroke="#6b7278"/><text font-size="11" x="30" y="80" text-anchor="middle" fill="#222" >1/8 in bit</text><path d="M84 8h130v58H84z" fill="#c8ac8b" stroke="#6b7278"/><path d="M96 66V30q0-12 12-12h106v48z" fill="#8f7257" stroke="#6b7278"/><circle cx="108" cy="30" r="12" fill="none" stroke="#e8590c" stroke-width="2" stroke-dasharray="3 2"/><path d="M108 30l-8-8" stroke="#e8590c" stroke-width="2"/><text x="150" y="48" text-anchor="middle" fill="#fff" font-size="11">R1/16 in corner</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,54 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-07", device: .wide)
+
+AppWindow(selected: "Compass rose, 6 in across", hint: "OK makes the pocket and the insert in one step") tools: {
+  WoodTools(active: "Inlay")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut") }
+        TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
+        TreeWidgetItem("Top", expanded: true) {
+          WoodChip(process: "cut")
+          TreeWidgetItem("Sketch: compass rose").selected()
+        }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  VStack { Viewport(picture: "SCR-WOOD-07/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5")
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    Text("Inlay").font(.headline)
+    HStack(spacing: 8) { Text("Pocket depth").frame(width: 92); LineEdit("1/8 in").state(.focused).id("E1"); Callout(1) }
+    HStack(spacing: 8) { Text("Insert stock").frame(width: 92); ComboBox(items: ["Maple 1/8 in"], currentText: "Maple 1/8 in").id("E2"); Callout(2) }
+    Separator()
+    HStack(spacing: 8) { Text("Fit").bold(); Callout(3) }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack { RadioButton("Tight (glue-in)"); Spacer(); Text("0.002 in per side").foregroundStyle(.secondary) }
+      HStack { RadioButton("Standard", checked: true); Spacer(); Text("0.005 in per side").foregroundStyle(.secondary) }
+      HStack { RadioButton("Loose"); Spacer(); Text("0.010 in per side").foregroundStyle(.secondary) }
+    }
+    .id("E3")
+    Separator()
+    HStack(spacing: 8) { Text("Minimum inside radius").bold(); Callout(4) }
+    VStack(alignment: .leading, spacing: 8) {
+      LineEdit("1/16 in").state(.hover)
+      Image("SCR-WOOD-07/bit.svg").frame(width: 226, height: 88).border(.separator).shadow(radius: 4)
+    }
+    .id("E4")
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Joinery"); Step(label: "Top"); Step(label: "Sketch: compass rose"); Step(label: "Inlay · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M430 236L832.7 468.5L537.4 639L134.7 406.5z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M134.7 429.8L537.4 662.2L537.4 639L134.7 406.5z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M832.7 491.8L537.4 662.2L537.4 639L832.7 468.5z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M331.5 292.9L734.2 525.4" fill="none" stroke="#7d6248" stroke-width="1.3"/><path d="M233.2 349.6L635.9 582.1" fill="none" stroke="#7d6248" stroke-width="1.3"/><path d="M408.5 254.6L530.7 332.9L677 403.4L797.8 482.5" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M370.9 276.3L493.1 354.6L639.4 425.1L760.2 504.2" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M311.9 310.4L434 388.7L580.3 459.2L701.1 538.2" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M268.9 335.2L391.1 413.5L537.4 484L658.2 563" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M209.9 369.3L332 447.6L478.3 518.1L599.1 597.2" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M172.3 391L294.4 469.3L440.7 539.8L561.5 618.9" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M597.6 437.5L517 445.5L534.7 467L497.5 456.7L483.7 503.3L469.9 456.7L432.7 467L450.4 445.5L369.8 437.5L450.4 429.5L432.7 408L469.9 418.3L483.7 371.7L497.5 418.3L534.7 408L517 429.5z" fill="#6f543c" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3"/><clipPath id="c"><path d="M597.6 437.5L517 445.5L534.7 467L497.5 456.7L483.7 503.3L469.9 456.7L432.7 467L450.4 445.5L369.8 437.5L450.4 429.5L432.7 408L469.9 418.3L483.7 371.7L497.5 418.3L534.7 408L517 429.5z" fill="#000"/></clipPath><g clip-path="url(#c)"><g transform="translate(0 5)"><path d="M597.6 437.5L517 445.5L534.7 467L497.5 456.7L483.7 503.3L469.9 456.7L432.7 467L450.4 445.5L369.8 437.5L450.4 429.5L432.7 408L469.9 418.3L483.7 371.7L497.5 418.3L534.7 408L517 429.5z" fill="#9b7b5c" stroke="#6b7278" stroke-width=".8"/></g></g><path d="M597.6 437.5L517 445.5L534.7 467L497.5 456.7L483.7 503.3L469.9 456.7L432.7 467L450.4 445.5L369.8 437.5L450.4 429.5L432.7 408L469.9 418.3L483.7 371.7L497.5 418.3L534.7 408L517 429.5z" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3"/><path d="M597.6 437.5L597.6 232.9" fill="none" stroke="#1f6fd0" stroke-dasharray="3 5" stroke-opacity=".7"/><path d="M483.7 503.3L483.7 298.7" fill="none" stroke="#1f6fd0" stroke-dasharray="3 5" stroke-opacity=".7"/><path d="M369.8 437.5L369.8 232.9" fill="none" stroke="#1f6fd0" stroke-dasharray="3 5" stroke-opacity=".7"/><path d="M483.7 371.7L483.7 167.1" fill="none" stroke="#1f6fd0" stroke-dasharray="3 5" stroke-opacity=".7"/><path d="M595.9 237.9L516.5 245.7L533.9 266.9L497.3 256.9L483.7 302.7L470.1 256.9L433.4 266.9L450.9 245.7L371.5 237.9L450.9 230.1L433.4 208.9L470.1 218.9L483.7 173.1L497.3 218.9L533.9 208.9L516.5 230.1z" fill="#cbb894" stroke="#6b7278"/><path d="M595.9 232.9L516.5 240.7L533.9 261.9L497.3 251.9L483.7 297.7L470.1 251.9L433.4 261.9L450.9 240.7L371.5 232.9L450.9 225.1L433.4 203.9L470.1 213.9L483.7 168.1L497.3 213.9L533.9 203.9L516.5 225.1z" fill="#f3ead6" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3"/><path d="M483.7 232.9L595.9 232.9" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L533.9 261.9" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L483.7 297.7" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L433.4 261.9" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L371.5 232.9" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L433.4 203.9" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L483.7 168.1" fill="none" stroke="#b8a888"/><path d="M483.7 232.9L533.9 203.9" fill="none" stroke="#b8a888"/><circle cx="597.6" cy="437.5" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="534.7" cy="467" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="483.7" cy="503.3" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="432.7" cy="467" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="369.8" cy="437.5" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="432.7" cy="408" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="483.7" cy="371.7" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="534.7" cy="408" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="595.9" cy="232.9" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="533.9" cy="261.9" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="483.7" cy="297.7" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="433.4" cy="261.9" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="371.5" cy="232.9" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="433.4" cy="203.9" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="483.7" cy="168.1" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><circle cx="533.9" cy="203.9" r="6" fill="none" stroke="#e8590c" stroke-width="2"/><path d="M601.9 229.9L645.9 206.9" fill="none" stroke="#e8590c"/><rect x="650.6" y="189.9" width="46.5" height="21" rx="3" fill="#fff" /><text x="673.9" y="204.9" text-anchor="middle" fill="#222" >R1/16</text><rect x="260.7" y="221.9" width="101.7" height="21" rx="3" fill="#fff" /><text x="311.5" y="236.9" text-anchor="middle" fill="#222" >Insert, maple</text><rect x="256.9" y="426.5" width="101.7" height="21" rx="3" fill="#fff" /><text x="307.8" y="441.5" text-anchor="middle" fill="#222" >Pocket 1/8 in</text><path d="M603.6 434.5L647.6 411.5" fill="none" stroke="#e8590c"/><rect x="652.3" y="394.5" width="46.5" height="21" rx="3" fill="#fff" /><text x="675.6" y="409.5" text-anchor="middle" fill="#222" >R1/16</text><circle cx="717.9" cy="200.9" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="717.9" y="205.9" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">5</text></svg>
\ No newline at end of file
```
