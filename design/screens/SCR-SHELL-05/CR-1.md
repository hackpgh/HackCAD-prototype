---
id: SCR-SHELL-05.CR-1
target: SCR-SHELL-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: e1f992dd67f4
to: bc2d32905a75
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,59 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "Toolbar: tool-set switcher and pictures", id: "SCR-SHELL-05", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 8) {
+  Text("Hide pictures: pausing on a tool shows its picture").bold()
+  ToolBar {
+    HStack(spacing: 2) { PushButton("Model", checked: true); PushButton("Motion"); PushButton("Electronics") }.id("E1").ref("F-TYPE-3.AC2"); Callout(1)
+    Separator()
+    HStack(spacing: 4) {
+      ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude")
+      ToolButton("Fillet").state(.hover).id("E4").ref("F-TYPE-5.AC2"); Callout(4)
+      ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror")
+      Separator()
+      ToolButton("Insert part"); ToolButton("Gear"); ToolButton("Test fit")
+    }
+    .id("E2").ref("F-TYPE-3.AC4"); Callout(2)
+    Spacer()
+    PushButton("Show pictures").id("E5"); Callout(5)
+  }
+  .frame(maxWidth: .infinity)
+  At(x: 520, y: 0) {
+    HStack(spacing: 10) {
+      HStack(alignment: .top, spacing: 12) {
+        Image("SCR-SHELL-05/tool-fillet.svg").resizable().frame(width: 112, height: 80)
+        VStack(alignment: .leading, spacing: 5) { Text("Fillet").font(.headline); Text("Round an edge").foregroundStyle(.secondary); Kbd("F") }
+        Spacer()
+      }
+      .padding(10).frame(width: 270).background(.surface).border(.separator).cornerRadius(4).shadow(radius: 4).id("E3").ref("F-TYPE-5.AC1")
+      Callout(3)
+    }
+  }
+  Separator()
+  Text("Show pictures: every tool shows what it does").bold()
+  ToolBar {
+    HStack(spacing: 2) { PushButton("Model", checked: true); PushButton("Motion"); PushButton("Electronics") }
+    Separator()
+    ToolCard(picture: "SCR-SHELL-05/tool-parameters.svg", name: "Parameters", line: "Named sizes")
+    ToolCard(picture: "SCR-SHELL-05/tool-sketch.svg", name: "Sketch", line: "Draw on a face")
+    ToolCard(picture: "SCR-SHELL-05/tool-extrude.svg", name: "Extrude", line: "Sketch to solid")
+    ToolCard(picture: "SCR-SHELL-05/tool-fillet.svg", name: "Fillet", line: "Round an edge", active: true)
+    ToolCard(picture: "SCR-SHELL-05/tool-hole.svg", name: "Hole", line: "Drill a hole")
+    ToolCard(picture: "SCR-SHELL-05/tool-pattern.svg", name: "Pattern", line: "Repeat copies")
+    ToolCard(picture: "SCR-SHELL-05/tool-mirror.svg", name: "Mirror", line: "Copy across a plane", width: 124)
+    Separator()
+    ToolCard(picture: "SCR-SHELL-05/tool-insert.svg", name: "Insert part", line: "From the library")
+    ToolCard(picture: "SCR-SHELL-05/tool-gear.svg", name: "Gear", line: "Gear pair")
+    ToolCard(picture: "SCR-SHELL-05/tool-testfit.svg", name: "Test fit", line: "Check it fits")
+    Spacer()
+    PushButton("Hide pictures")
+  }
+  .frame(maxWidth: .infinity)
+  HStack(spacing: 10) {
+    Text("You know these tools now. Hide the pictures to see more of your model?"); PushButton("Hide pictures"); PushButton("Keep them"); Callout(6); Spacer()
+  }
+  .padding(8).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E6").ref("F-TYPE-5.AC3")
+}
+.padding(12).frame(width: 1440)
--- /dev/null
+++ b/tool-extrude.svg
@@ -0,0 +1,6 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="15.0,11.0 25.9,17.3 36.8,11.0 25.9,4.7" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="15.0,25.0 25.9,31.3 25.9,17.3 15.0,11.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="25.9,31.3 36.8,25.0 36.8,11.0 25.9,17.3" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="15.0,25.0 25.9,31.3 36.8,25.0 25.9,18.7" fill="none" stroke="#e8590c" stroke-width="1.6" stroke-linejoin="round" stroke-dasharray="3 2"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-fillet.svg
@@ -0,0 +1,15 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="27.1,31.0 27.1,24.0 39.2,17.0 39.2,24.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="21.1,13.5 15.0,10.0 27.1,3.0 33.2,6.5" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="23.3,15.2 21.1,13.5 33.2,6.5 35.4,8.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="27.1,24.0 26.6,21.0 38.8,14.0 39.2,17.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="25.3,17.9 23.3,15.2 35.4,8.2 37.4,10.9" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="26.6,21.0 25.3,17.9 37.4,10.9 38.8,14.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="15.0,24.0 27.1,31.0 27.1,24.0 26.6,21.0 25.3,17.9 23.3,15.2 21.1,13.5 15.0,10.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="27.1,24.0 26.6,21.0 38.8,14.0 39.2,17.0" fill="#f7b98b" stroke="#e8894a" stroke-width="0.6" stroke-linejoin="round" />
+<polygon points="26.6,21.0 25.3,17.9 37.4,10.9 38.8,14.0" fill="#f7b98b" stroke="#e8894a" stroke-width="0.6" stroke-linejoin="round" />
+<polygon points="25.3,17.9 23.3,15.2 35.4,8.2 37.4,10.9" fill="#f7b98b" stroke="#e8894a" stroke-width="0.6" stroke-linejoin="round" />
+<polygon points="23.3,15.2 21.1,13.5 33.2,6.5 35.4,8.2" fill="#f7b98b" stroke="#e8894a" stroke-width="0.6" stroke-linejoin="round" />
+<polyline points="21.1,13.5 27.1,17.0 27.1,24.0" fill="none" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-dasharray="2 2"/>
+<polyline points="27.1,17.0 39.2,10.0" fill="none" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-dasharray="2 2"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-fit.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<path d="M14 6h28v28H14z" fill="#d9dde2" stroke="#6b7278" stroke-width="1.3"/><circle cx="28" cy="20" r="10" fill="#f1f3f5" stroke="#6b7278"/><circle cx="28" cy="20" r="8" fill="#f7b98b" stroke="#e8590c"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-gear.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="39.0,20.9 38.7,22.6 40.9,25.4 39.9,27.3 36.4,27.1 35.1,28.4 35.3,31.9 33.4,32.9 30.6,30.7 28.9,31.0 26.9,34.0 24.7,33.6 23.8,30.2 22.3,29.4 18.9,30.6 17.4,29.1 18.6,25.7 17.8,24.2 14.4,23.3 14.0,21.1 17.0,19.1 17.3,17.4 15.1,14.6 16.1,12.7 19.6,12.9 20.9,11.6 20.7,8.1 22.6,7.1 25.4,9.3 27.1,9.0 29.1,6.0 31.3,6.4 32.2,9.8 33.7,10.6 37.1,9.4 38.6,10.9 37.4,14.3 38.2,15.8 41.6,16.7 42.0,18.9" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><circle cx="28" cy="20" r="4.5" fill="#f1f3f5" stroke="#6b7278"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-hole.svg
@@ -0,0 +1,6 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="12.0,15.6 25.3,23.3 38.7,15.6 25.3,7.9" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="12.0,24.0 25.3,31.7 25.3,23.3 12.0,15.6" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="25.3,31.7 38.7,24.0 38.7,15.6 25.3,23.3" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="28.7,17.6 29.4,17.1 29.9,16.5 30.1,15.9 30.1,15.3 29.9,14.7 29.4,14.1 28.7,13.6 27.9,13.3 26.9,13.0 25.9,12.8 24.8,12.8 23.8,13.0 22.8,13.3 21.9,13.6 21.3,14.1 20.8,14.7 20.6,15.3 20.6,15.9 20.8,16.5 21.3,17.1 21.9,17.6 22.8,17.9 23.8,18.2 24.8,18.4 25.9,18.4 26.9,18.2 27.9,17.9" fill="#f7b98b" stroke="#e8894a" stroke-width="1.3" stroke-linejoin="round" />
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-insert.svg
@@ -0,0 +1,6 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="11.0,13.0 22.3,19.5 33.5,13.0 22.3,6.5" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="11.0,26.0 22.3,32.5 22.3,19.5 11.0,13.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="22.3,32.5 33.5,26.0 33.5,13.0 22.3,19.5" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<circle cx="44" cy="10" r="7" fill="#2b8a3e"/><path d="M44 6v8M40 10h8" stroke="#fff" stroke-width="2"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-mirror.svg
@@ -0,0 +1,9 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="5.0,13.5 14.1,18.8 23.2,13.5 14.1,8.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="5.0,24.0 14.1,29.2 14.1,18.8 5.0,13.5" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="14.1,29.2 23.2,24.0 23.2,13.5 14.1,18.8" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="33.0,13.5 42.1,18.8 51.2,13.5 42.1,8.2" fill="#dbeafb" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="33.0,24.0 42.1,29.2 42.1,18.8 33.0,13.5" fill="#cfe2f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="42.1,29.2 51.2,24.0 51.2,13.5 42.1,18.8" fill="#c2d9f3" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<path d="M28 5v30" stroke="#e8590c" stroke-width="1.6" stroke-dasharray="4 3"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-parameters.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<rect x="10" y="5" width="36" height="30" rx="2" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M10 15h36M10 25h36M28 5v30" stroke="#6b7278"/><path d="M14 10h10M14 20h8M14 30h10" stroke="#1f6fd0" stroke-width="2"/><path d="M32 10h8M32 20h6M32 30h8" stroke="#e8590c" stroke-width="2"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-pattern.svg
@@ -0,0 +1,11 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="5.0,10.0 11.1,13.5 17.1,10.0 11.1,6.5" fill="#f7b98b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="5.0,17.0 11.1,20.5 11.1,13.5 5.0,10.0" fill="#f0a068" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="11.1,20.5 17.1,17.0 17.1,10.0 11.1,13.5" fill="#e8894a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="20.0,17.0 26.1,20.5 32.1,17.0 26.1,13.5" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="20.0,24.0 26.1,27.5 26.1,20.5 20.0,17.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="26.1,27.5 32.1,24.0 32.1,17.0 26.1,20.5" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="35.0,24.0 41.1,27.5 47.1,24.0 41.1,20.5" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="35.0,31.0 41.1,34.5 41.1,27.5 35.0,24.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="41.1,34.5 47.1,31.0 47.1,24.0 41.1,27.5" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-sketch.svg
@@ -0,0 +1,5 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="8.0,24.0 25.3,34.0 42.6,24.0 25.3,14.0" fill="#e3effc" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="17.7,23.4 26.4,28.4 32.9,24.6 24.2,19.6" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-linejoin="round" />
+<path d="M36 12l9-9 3 3-9 9-4 1z" fill="#f0a068" stroke="#6b7278"/>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/tool-testfit.svg
@@ -0,0 +1,9 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<polygon points="5.0,13.0 14.5,18.5 24.1,13.0 14.5,7.5" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="5.0,24.0 14.5,29.5 14.5,18.5 5.0,13.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="14.5,29.5 24.1,24.0 24.1,13.0 14.5,18.5" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="30.0,13.0 39.5,18.5 49.1,13.0 39.5,7.5" fill="#f7b98b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="30.0,24.0 39.5,29.5 39.5,18.5 30.0,13.0" fill="#f0a068" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="39.5,29.5 49.1,24.0 49.1,13.0 39.5,18.5" fill="#e8894a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<path d="M25 8l3 4 6-8" fill="none" stroke="#2b8a3e" stroke-width="2.2"/>
+</svg>
\ No newline at end of file
```
