---
id: SCR-WOOD-03.CR-1
target: SCR-WOOD-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 040bb3ac70a6
to: 9d0f1939db94
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/box.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 106 66" width="106" height="66" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="106" height="66" fill="#f1f3f5"/><path d="M12 10h40v9H40v9h12v9H40v9h12v10H12z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.2"/><path d="M94 10H66v9H54v9h12v9H54v9h12v10h28z" fill="#cbb894" stroke="#6b7278" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/dado.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 106 66" width="106" height="66" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="106" height="66" fill="#f1f3f5"/><path d="M14 12h20v12h10v14H34v16H14z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.2"/><path d="M36 25h56v12H36z" fill="#cbb894" stroke="#6b7278" stroke-width="1.2"/><path d="M34 24h-7v14h7" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/dowel.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 106 66" width="106" height="66" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="106" height="66" fill="#f1f3f5"/><path d="M12 10h26v46H12z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.2"/><path d="M64 10h28v46H64z" fill="#cbb894" stroke="#6b7278" stroke-width="1.2"/><path d="M44 20h14v6H44zM44 40h14v6H44z" fill="#b89a78" stroke="#6b7278" stroke-width="1.2"/><circle cx="32" cy="23" r="3.5" fill="#8f7f60"/><circle cx="32" cy="43" r="3.5" fill="#8f7f60"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,51 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-03", device: .wide)
+
+AppWindow(selected: "2 parts selected", hint: "Exploded slightly so you can see the tenon") tools: {
+  WoodTools(active: "Joinery")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Long apron × 2") { WoodChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Short apron × 2") { WoodChip(process: "cut") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  Viewport(picture: "SCR-WOOD-03/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 8) {
+    HStack(spacing: 8) { Text("Joint type").bold(); Callout(1) }
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(alignment: .top, spacing: 6) { PictureChoice(picture: "SCR-WOOD-03/dado.svg", name: "Dado", width: 122, height: 60); PictureChoice(picture: "SCR-WOOD-03/rabbet.svg", name: "Rabbet", width: 122, height: 60) }
+      HStack(alignment: .top, spacing: 6) { PictureChoice(picture: "SCR-WOOD-03/mortise.svg", name: "Mortise and tenon", width: 122, height: 60, selected: true); PictureChoice(picture: "SCR-WOOD-03/dowel.svg", name: "Dowel", width: 122, height: 60) }
+      HStack(alignment: .top, spacing: 6) { PictureChoice(picture: "SCR-WOOD-03/pocket.svg", name: "Pocket hole", width: 122, height: 60); PictureChoice(picture: "SCR-WOOD-03/box.svg", name: "Box joint", width: 122, height: 60) }
+    }
+    .id("E1")
+    HStack(spacing: 8) { Text("Parts").bold(); Callout(2) }
+    HStack(spacing: 8) { Text("Leg gets the mortise · Apron goes in"); Spacer(); PushButton("Swap") }.id("E2")
+    HStack(spacing: 8) { Text("Sizes").bold(); Callout(3) }
+    FormLayout {
+      FormRow("Tenon thickness:") { LineEdit("1/4").state(.focused) }
+      FormRow("Length:") { LineEdit("1") }
+      FormRow("Shoulders:") { ComboBox(items: ["all round"], currentText: "all round") }
+    }
+    .id("E3")
+    HStack(spacing: 8) { CheckBox("Apply to all 4 aprons", checked: true).id("E4"); Callout(4) }
+    HStack(spacing: 8) { Text("✓ 8 joints · 4 parts got longer").foregroundStyle(.green).id("E5"); Callout(5) }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Leg blank"); Step(label: "Revolve leg"); Step(label: "Pattern"); Step(label: "Aprons"); Step(label: "Joinery · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/mortise.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 106 66" width="106" height="66" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="106" height="66" fill="#f1f3f5"/><path d="M12 8h24v50H12z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.2"/><path d="M22 24h14v18H22z" fill="#8f7f60" stroke="#6b7278" stroke-width="1.2"/><path d="M60 16h34v34H60z" fill="#cbb894" stroke="#6b7278" stroke-width="1.2"/><path d="M44 25h16v16H44z" fill="#e8c9a0" stroke="#6b7278" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/pocket.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 106 66" width="106" height="66" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="106" height="66" fill="#f1f3f5"/><path d="M12 10h16v46H12z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.2"/><path d="M28 20h64v26H28z" fill="#cbb894" stroke="#6b7278" stroke-width="1.2"/><path d="M62 20h16L40 37l-5-3z" fill="#f1f3f5" stroke="#6b7278" stroke-width="1.2"/><path d="M70 22L20 38" stroke="#555" stroke-width="3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/rabbet.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 106 66" width="106" height="66" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="106" height="66" fill="#f1f3f5"/><path d="M14 54V14h10v12h10v28z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.2"/><path d="M28 12h64v12H28z" fill="#cbb894" stroke="#6b7278" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M168.8 346.2L178 373.8L167.5 393.8L178 416.2L184.1 466.2L172.4 516.2L174.9 606.2A55.1 31.8 0 0 0 285.1 606.2L285.1 606.2L287.6 516.2L275.9 466.2L282 416.2L292.5 393.8L282 373.8L291.2 346.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M168.8 346.2A61.2 35.4 0 0 0 291.2 346.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M178 373.8A52 30.1 0 0 0 282 373.8" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M167.5 393.8A62.5 36.1 0 0 0 292.5 393.8" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M178 416.2A52 30.1 0 0 0 282 416.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M184.1 466.2A45.9 26.5 0 0 0 275.9 466.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M172.4 516.2A57.6 33.2 0 0 0 287.6 516.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M230 40L327.4 96.2L230 152.5L132.6 96.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M132.6 346.2L230 402.5L230 152.5L132.6 96.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.4 346.2L230 402.5L230 152.5L327.4 96.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M284.1 316.2L273.3 322.5L273.3 182.5L284.1 176.2z" fill="#4b3d2c" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M278.9 319.2L361.2 366.8" fill="none" stroke="#1f6fd0" stroke-dasharray="3 4"/><path d="M278.9 179.2L361.2 226.8" fill="none" stroke="#1f6fd0" stroke-dasharray="3 4"/><path d="M366.4 223.8L409.7 248.8L398.9 255L355.6 230z" fill="#1f6fd0" fill-opacity=".35" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M355.6 370L398.9 395L398.9 255L355.6 230z" fill="#1f6fd0" fill-opacity=".3" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M409.7 388.8L398.9 395L398.9 255L409.7 248.8z" fill="#1f6fd0" fill-opacity=".4" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M420.5 212.5L706.3 377.5L673.8 396.2L388 231.2z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M388 431.2L673.8 596.2L673.8 396.2L388 231.2z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M706.3 577.5L673.8 596.2L673.8 396.2L706.3 377.5z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M388 431.2L673.8 596.2L673.8 396.2L388 231.2z" fill="#1f6fd0" fill-opacity=".16" stroke="#1f6fd0" stroke-width="2"/><path d="M420.5 212.5L706.3 377.5L673.8 396.2L388 231.2z" fill="#1f6fd0" fill-opacity=".16" stroke="#1f6fd0" stroke-width="2"/><path d="M401 398.8L517.9 460.2L660.8 551.8" fill="none" stroke="#a5876a"/><path d="M401 353.8L517.9 415.2L660.8 506.8" fill="none" stroke="#a5876a"/><path d="M401 308.8L517.9 370.2L660.8 461.8" fill="none" stroke="#a5876a"/><path d="M401 268.8L517.9 330.2L660.8 421.8" fill="none" stroke="#a5876a"/><path d="M355.6 392L398.9 417" fill="none" stroke="#444"/><path d="M355.6 387L355.6 397" fill="none" stroke="#444"/><path d="M398.9 412L398.9 422" fill="none" stroke="#444"/><rect x="325.6" y="415" width="67.2" height="21" rx="3" fill="#fff" /><text x="359.2" y="430" text-anchor="middle" fill="#222" >Length 1</text><path d="M362.1 223.2L388.1 162.2" fill="none" stroke="#444"/><rect x="330.5" y="141.2" width="143.1" height="21" rx="3" fill="#fff" /><text x="402.1" y="156.2" text-anchor="middle" fill="#222" >Tenon thickness 1/4</text><rect x="163.9" y="237.8" width="32.7" height="21" rx="3" fill="#fff" /><text x="180.2" y="252.8" text-anchor="middle" fill="#222" >Leg</text><rect x="503.4" y="415.2" width="81" height="21" rx="3" fill="#fff" /><text x="543.9" y="430.2" text-anchor="middle" fill="#222" >Long apron</text></svg>
\ No newline at end of file
```
