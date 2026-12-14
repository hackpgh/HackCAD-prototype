---
id: DLG-DRAW-01.CR-1
target: DLG-DRAW-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 2c886af4a075
to: 4afeb5e7b702
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/all.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 32" width="48" height="32" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="48" height="32" fill="#f1f3f5"/><rect x="15" y="3" width="18" height="26" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" /><path d="M15 12L33 12" stroke="#6b7278" stroke-width="1.1" fill="none" /><path d="M15 20L33 20" stroke="#6b7278" stroke-width="1.1" fill="none" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/back.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 32" width="48" height="32" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="48" height="32" fill="#f1f3f5"/><rect x="14" y="3" width="20" height="26" fill="#eceae4" stroke="#6b7278" stroke-width="1.3" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/first.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 78" width="160" height="78" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="160" height="78" fill="#ffffff"/><rect x="50" y="14" width="44" height="26" fill="#fff" stroke="#222" stroke-width="1.3" /><circle cx="62" cy="27" r="5" fill="none" stroke="#222" stroke-width="1.2" /><rect x="50" y="50" width="44" height="14" fill="#fff" stroke="#222" stroke-width="1.3" /><path d="M57 50L57 64" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><path d="M67 50L67 64" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><rect x="24" y="14" width="14" height="26" fill="#fff" stroke="#222" stroke-width="1.3" /><path d="M24 22L38 22" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><path d="M24 32L38 32" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><text x="100" y="30" font-size="10" fill="#222" >Front</text><text x="100" y="61" font-size="10" fill="#222" >Top</text><text x="31" y="52" font-size="10" text-anchor="middle" fill="#222" >Right</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,40 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "New sheet", id: "DLG-DRAW-01", device: .fit, chrome: "windows", window: "dialog")
+
+HStack(alignment: .top, spacing: 20) {
+  VStack(alignment: .leading, spacing: 8) {
+    HStack(spacing: 8) { Text("What to draw").bold(); Callout(1) }
+    ListWidget {
+      ListWidgetItem("bookshelf") { Image("DLG-DRAW-01/all.svg").frame(width: 48, height: 32) }
+      ListWidgetItem("Side panel L") { Image("DLG-DRAW-01/side.svg").frame(width: 48, height: 32) }
+      ListWidgetItem("✓ Shelf") { Image("DLG-DRAW-01/shelf.svg").frame(width: 48, height: 32) }.selected()
+      ListWidgetItem("Back panel") { Image("DLG-DRAW-01/back.svg").frame(width: 48, height: 32) }
+    }
+    .id("E1")
+    HStack(spacing: 8) { Text("Sheet").bold(); Callout(2) }
+    VStack(alignment: .leading, spacing: 8) {
+      ListWidget { ListWidgetItem("✓ Letter").selected(); ListWidgetItem("Tabloid"); ListWidgetItem("A4"); ListWidgetItem("A3") }
+      HStack(spacing: 18) { RadioButton("Landscape", checked: true); RadioButton("Portrait") }
+    }
+    .id("E2")
+    HStack(spacing: 8) { Text("Projection").bold(); Callout(3) }
+    HStack(spacing: 8) {
+      PictureButton(picture: "DLG-DRAW-01/third.svg", name: "Third angle (US)", w: 148, h: 72, width: 162, selected: true)
+      PictureButton(picture: "DLG-DRAW-01/first.svg", name: "First angle (Europe)", w: 148, h: 72, width: 162)
+    }
+    .id("E3")
+  }
+  .frame(width: 332)
+  VStack(alignment: .leading, spacing: 8) {
+    HStack(spacing: 8) { Text("Template").bold(); Callout(4) }
+    HStack(spacing: 18) { RadioButton("Plain"); RadioButton("Shop drawing"); RadioButton("Woodworking plan", checked: true); RadioButton("Casting") }.id("E4")
+    HStack(spacing: 8) { Text("Preview").bold(); Callout(5); Spacer(); Text("Scale 1:4") }.padding(.top, 8)
+    Image("DLG-DRAW-01/preview.svg").resizable().frame(width: 440, height: 346).id("E5")
+    Spacer()
+    HStack(spacing: 8) { Spacer(); PushButton("Create sheet", default: true).state(.focused).id("E6"); Callout(6) }
+  }
+  .frame(width: 440)
+}
+.padding(16).frame(width: 824)
--- /dev/null
+++ b/preview.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 420 330" width="420" height="330" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="420" height="330" fill="#dde1e5"/><rect x="15" y="15" width="396" height="306" fill="#c3c8ce" stroke="none" stroke-width="1.3" /><rect x="12" y="12" width="396" height="306" fill="#fff" stroke="#9aa1a9" stroke-width="1" /><rect x="21" y="21" width="378" height="288" fill="none" stroke="#8d96a0" stroke-width="1.2" /><rect x="36" y="52" width="216" height="101.2" fill="#dfe2e6" stroke="#8d96a0" stroke-width="1.2" /><rect x="36" y="183.2" width="216" height="6.5" fill="#dfe2e6" stroke="#8d96a0" stroke-width="1.2" /><path d="M183.5 275.3L150 294.6L150 291.5L183.5 272.2z" fill="#dfe2e6" stroke="#8d96a0" stroke-width="1.1" /><path d="M150 294.6L78.5 253.3L78.5 250.3L150 291.5z" fill="#cfd4d9" stroke="#8d96a0" stroke-width="1.1" /><path d="M112 230.9L183.5 272.2L150 291.5L78.5 250.3z" fill="#dfe2e6" stroke="#8d96a0" stroke-width="1.1" /><rect x="274" y="183.2" width="101.2" height="6.5" fill="#dfe2e6" stroke="#8d96a0" stroke-width="1.2" /><text x="144" y="107.6" font-size="12" text-anchor="middle" fill="#222" >Top</text><text x="144" y="203.7" font-size="12" text-anchor="middle" fill="#222" >Front</text><text x="324.6" y="203.7" font-size="12" text-anchor="middle" fill="#222" >Right</text><rect x="249" y="257" width="150" height="52" fill="#dfe2e6" stroke="#8d96a0" stroke-width="1.2" /><text x="259" y="288" font-size="12" fill="#222" >Title block</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/shelf.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 32" width="48" height="32" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="48" height="32" fill="#f1f3f5"/><path d="M44.5 18L35.9 23L35.9 21L44.5 16z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" /><path d="M35.9 23L16.8 12L16.8 10L35.9 21z" fill="#c4b698" stroke="#6b7278" stroke-width="1.3" /><path d="M25.5 5L44.5 16L35.9 21L16.8 10z" fill="#eceae4" stroke="#6b7278" stroke-width="1.3" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/side.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 32" width="48" height="32" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="48" height="32" fill="#f1f3f5"/><rect x="19" y="3" width="10" height="26" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/third.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 78" width="160" height="78" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="160" height="78" fill="#ffffff"/><rect x="50" y="40" width="44" height="26" fill="#fff" stroke="#222" stroke-width="1.3" /><circle cx="62" cy="53" r="5" fill="none" stroke="#222" stroke-width="1.2" /><rect x="50" y="14" width="44" height="14" fill="#fff" stroke="#222" stroke-width="1.3" /><path d="M57 14L57 28" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><path d="M67 14L67 28" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><rect x="106" y="40" width="14" height="26" fill="#fff" stroke="#222" stroke-width="1.3" /><path d="M106 48L120 48" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><path d="M106 58L120 58" stroke="#222" stroke-width="0.9" fill="none" stroke-dasharray="3 2"/><text x="44" y="26" font-size="10" text-anchor="end" fill="#222" >Top</text><text x="44" y="57" font-size="10" text-anchor="end" fill="#222" >Front</text><text x="126" y="57" font-size="10" fill="#222" >Right</text></svg>
\ No newline at end of file
```
