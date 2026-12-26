---
id: DLG-SKETCH-05.CR-4
target: DLG-SKETCH-05
kind: correction
version: pending
date: 2026-12-25
issue: "#340"
summary: "as built (#340): the sides are three buttons with pictures; the choices wait for the shape, and the previews give way in a low view"
pins: [definition@0.11.2]
from: 1151e9874d7a
to: bdaeea4623c1
---

## Clauses

@ S3 edit
~ state library part: a card of the library rail (SCR-LIB-01) was dropped on the canvas of an open sketch → the question reads "How do you want to use the shape of Hex nut (metric) M3?", E3 is shown with the side chosen last, and E1 and E2 are the same two [-choices-]{+choices, grey until the shape is made; where the view is too low for the whole card, as at 200 % in a small window, the previews of E1 and E2 are left out and their names and lines stay+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -27,3 +27,13 @@
       Text("How do you want to use this sketch?").bold()
-      HStack(spacing: 8) { Label("Library part, seen from:"); SegmentedControl(items: ["Top", "Front", "Side"], selection: "Top").frame(width: 160); CheckBox("With inner edges"); Callout(3) }.id("E3")
+      VStack(alignment: .leading, spacing: 4) {
+        HStack(spacing: 6) { Text("Only for a library part, for which the question names the part:").font(.caption).foregroundStyle(.secondary); Callout(3) }
+        Label("Seen from:")
+        HStack(alignment: .top, spacing: 6) {
+          VStack(spacing: 3) { Image("DLG-SKETCH-05/seen-top.svg").resizable().frame(width: 64, height: 44); PushButton("Top", checked: true).frame(width: 70) }
+          VStack(spacing: 3) { Image("DLG-SKETCH-05/seen-front.svg").resizable().frame(width: 64, height: 44); PushButton("Front").frame(width: 70) }
+          VStack(spacing: 3) { Image("DLG-SKETCH-05/seen-side.svg").resizable().frame(width: 64, height: 44); PushButton("Side").frame(width: 70) }
+        }
+        CheckBox("With inner edges")
+      }
+      .id("E3")
       HStack(alignment: .top, spacing: 10) {
@@ -41,3 +51,3 @@
     }
-    .position(x: 684, y: 510)
+    .position(x: 684, y: 440)
   }
--- /dev/null
+++ b/seen-front.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 44" width="64" height="44"><rect width="64" height="44" fill="#ffffff"/><g stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"><path d="M7 11H57V33H7z"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/seen-side.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 44" width="64" height="44"><rect width="64" height="44" fill="#ffffff"/><g stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"><path d="M9 10H55V34H9z"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/seen-top.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 44" width="64" height="44"><rect width="64" height="44" fill="#ffffff"/><g stroke="#1b1f23" stroke-width="1.6" fill="none" stroke-linejoin="round"><path d="M13 22L22.5 5.5H41.5L51 22L41.5 38.5H22.5z"/></g></svg>
\ No newline at end of file
```
