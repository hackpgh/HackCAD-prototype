---
id: SCR-LIB-01.CR-7
target: SCR-LIB-01
kind: correction
version: pending
date: 2026-12-25
issue: "#340"
summary: "as built (#340): the sides are three buttons with pictures, grey while the outlines are being made"
pins: [definition@0.11.2]
from: f6311a84cbab
to: 9af02b8b9460
---

## Clauses

@ S6 edit
~ shape not available:{+ while the outlines are being made the sides and both buttons are grey;+} a side from which the part has no outline that can be used is grey, with the reason as its hover text; a shape with curves that cannot have rules comes in held together as one, and a line says so.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -38,3 +38,3 @@
     Viewport(picture: "SCR-LIB-01/viewport.svg", cube: "shared/cube-iso.svg")
-    At(x: 8, y: 268) { Popup(width: 330, edge: .blue) {
+    At(x: 8, y: 190) { Popup(width: 330, edge: .blue) {
       VStack(alignment: .leading, spacing: 9) {
@@ -47,3 +47,8 @@
           HStack(spacing: 6) { Text("With a sketch open, in place of Insert as:").font(.caption).foregroundStyle(.secondary); Callout(9) }
-          HStack(spacing: 8) { Label("Seen from:").frame(width: 70); SegmentedControl(items: ["Top", "Front", "Side"], selection: "Top").frame(width: 220) }
+          Label("Seen from:")
+          HStack(alignment: .top, spacing: 6) {
+            VStack(spacing: 3) { Image("SCR-LIB-01/seen-top.svg").resizable().frame(width: 64, height: 44); PushButton("Top", checked: true).frame(width: 70) }
+            VStack(spacing: 3) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 64, height: 44); PushButton("Front").frame(width: 70) }
+            VStack(spacing: 3) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 64, height: 44); PushButton("Side").frame(width: 70) }
+          }
           CheckBox("With inner edges")
--- /dev/null
+++ b/seen-front.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 44" width="64" height="44"><rect width="64" height="44" fill="#ffffff"/><g stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"><path d="M5 20H59V24H5z"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/seen-top.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 44" width="64" height="44"><rect width="64" height="44" fill="#ffffff"/><g stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"><circle cx="32" cy="22" r="17"/></g></svg>
\ No newline at end of file
```
