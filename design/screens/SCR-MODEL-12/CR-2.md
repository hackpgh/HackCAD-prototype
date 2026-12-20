---
id: SCR-MODEL-12.CR-2
target: SCR-MODEL-12
kind: correction
version: 0.15.10
date: 2026-12-20
issue: "#47"
summary: "as built (#47): Edge profile picks a sketch from a drop-down and tangent chains of edges; fits grow a cut and shrink a join; Turn row; red in the panel; edges of another body read at the step; no thumbnails or Sketch a new one"
pins: [definition@0.10.1]
from: 031a50ce9f34
to: 00eb0f7a6644
---

## Clauses

@ E1 replace
- Profile | a sketch, or one of the recent profiles with a picture | "Sketch a new one" opens a sketch across the first edge.
+ Profile | drop-down of the sketches of the part, newest first, "Pick a sketch" while none is chosen | the profile is read in the sketch's own X and Y, whatever plane it lies on.
@ E2 replace
- Edges | picked edges | a tangent chain is picked together.
+ Edges | the number of picked edges ("8 edges"), with a cross that takes them all away | a click on an edge picks its tangent chain; a click on a picked edge takes its chain out.
@ E3 edit
~ Operation |{+ three toggle buttons+} Cut, Join, New body | Cut by default.
@ E4 replace
- Fit | None, Clearance, Running, Slip, Press | for shapes that must match another.
+ Fit | None, Clearance, Running, Slip, Press, each with what it does ("Slip · Slides in by hand") | the gap makes a cut larger and a join or a new body smaller.
@ E5 edit
~ Upside down and Other side | two {+toggle +}buttons{+ in the row Turn+} | turn the profile over or to the other side of the edge.
@ S1 edit
~ no profile yet: "Pick a profile sketch, or sketch a new [-one".-]{+one" in the status bar; with a profile and no edge, "Click the edges to run the profile along".+}
@ S3 edit
~ profile too wide for a corner: the corner is red, "Profile too wide for this [-corner".-]{+corner: <the corner's name>" in red in the panel, and OK is off.+}
@ A1 edit
~ the buttons have [-names-]{+names,+} [-as-]{+and+} [-well-]{+every+} [-as-]{+field+} [-pictures.-]{+an accessible name.+}

## Files

```diff
--- a/lip.svg
+++ /dev/null
@@ -1 +0,0 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 48" width="72" height="48" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="72" height="48" fill="#fff"/><path d="M22 42L22 6L27 6L46 24L46 36L40 42z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4"/></svg>
\ No newline at end of file
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -12,3 +12,3 @@
       TreeWidgetItem("Bin body") { ProcessChip(process: "print", on: true) }.selected()
-      TreeWidgetItem("Sketch: edge profile")
+      TreeWidgetItem("Sketch 3")
     }
@@ -20,13 +20,4 @@
   VBoxLayout(spacing: 11) {
-    VStack(alignment: .leading, spacing: 6) {
-      HStack(spacing: 6) { Text("Profile:"); Callout(1) }
-      HStack(spacing: 6) {
-        VStack(spacing: 3) { Image("SCR-MODEL-12/lip.svg").resizable().frame(width: 72, height: 48).border(.blue, width: 2); Text("Edge sketch").font(.caption).bold() }
-        VStack(spacing: 3) { Image("SCR-MODEL-12/round.svg").resizable().frame(width: 72, height: 48).border(.separator); Text("Roundover").font(.caption) }
-        VStack(spacing: 3) { Image("SCR-MODEL-12/ogee.svg").resizable().frame(width: 72, height: 48).border(.separator); Text("Ogee").font(.caption) }
-      }
-      PushButton("Sketch a new one")
-    }
-    .id("E1")
-    FormLayout { FormRow("Edges:") { LineEdit("8 edges", clearButtonEnabled: true); Callout(2) }.id("E2") }
+    FormLayout { FormRow("Profile:") { ComboBox(items: ["Sketch 3", "Sketch 2"], currentText: "Sketch 3"); Callout(1) }.id("E1") }
+    FormLayout { FormRow("Edges:") { Text("8 edges"); ToolButton("×"); Callout(2) }.id("E2") }
     VStack(alignment: .leading, spacing: 5) {
@@ -37,6 +28,3 @@
     FormLayout { FormRow("Fit:") { ComboBox(items: ["None", "Clearance", "Running", "Slip", "Press"], currentText: "None"); Callout(4) }.id("E4") }
-    HStack(spacing: 6) {
-      HStack(spacing: 6) { PushButton("Upside down", checked: true); PushButton("Other side") }.id("E5")
-      Callout(5)
-    }
+    FormLayout { FormRow("Turn:") { PushButton("Upside down", checked: true); PushButton("Other side"); Callout(5) }.id("E5") }
     FormLayout { FormRow("Inset:") { LineEdit("0 mm").state(.focused); Callout(6) }.id("E6") }
--- a/ogee.svg
+++ /dev/null
@@ -1 +0,0 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 48" width="72" height="48" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="72" height="48" fill="#fff"/><path d="M14 42L14 10L22 10L22 10L24.4 10.2L26.8 10.8L29 11.9L31 13.3L32.7 15L34.1 17L35.2 19.2L35.8 21.6L36 24L36 24L36.2 26.4L36.8 28.8L37.9 31L39.3 33L41 34.7L43 36.1L45.2 37.2L47.6 37.8L50 38L56 38L56 42z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4"/></svg>
\ No newline at end of file
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Pick a profile, pick the edges. The path and the corners are worked out by the tool.
+
+**As built (#47).** The profile is chosen from the part's sketches in a drop-down; the pictures of recent profiles and a "Sketch a new one" button that opens a sketch across the first edge are not built yet, so a new profile is drawn with the Sketch tool first. The sketch can lie on any plane: its own X runs into the face the edge bounds and its Y up the other face. While the tool is on, a new sketch appears in the list.
--- a/round.svg
+++ /dev/null
@@ -1 +0,0 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 48" width="72" height="48" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="72" height="48" fill="#fff"/><path d="M16 42L16 8L26 8L30.5 8.4L34.9 9.6L39 11.5L42.7 14.1L45.9 17.3L48.5 21L50.4 25.1L51.6 29.5L52 34L52 42z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4"/></svg>
\ No newline at end of file
```
