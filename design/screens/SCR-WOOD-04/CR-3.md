---
id: SCR-WOOD-04.CR-3
target: SCR-WOOD-04
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: ea68bfc9e660
to: fc8fb863d301
---

## Clauses

@ E4 edit
~ Explode slider | — | from together to apart; "▶ Play" steps through the [-order-]{+order, one second a part,+} and turns into "❚❚ Pause"
@ I1 edit
~ entry: "Test fit" in the toolbar; it also runs {+by itself +}after [-every-]{+each+} [-joint-]{+change of a project that has joints+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(selected: "Nothing selected", hint: "Space plays or pauses the build order · left and right arrows step") tools: {
+AppWindow(selected: "Nothing selected", hint: "Space plays or pauses the build order · left and right arrows step · Esc closes") tools: {
   WoodTools(active: "Test fit")
@@ -28,4 +28,5 @@
 } right: {
-  Label("Test fit")
+  Label("Properties")
   VBoxLayout(spacing: 10) {
+    Text("Test fit").font(.headline)
     HStack(spacing: 8) { Text("⚠ 2 places to look at").font(.headline).foregroundStyle(.orange).id("E1"); Callout(1) }
```
