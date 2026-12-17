---
id: SCR-SKETCH-04.CR-4
target: SCR-SKETCH-04
kind: correction
version: 0.8.16
date: 2026-12-17
issue: "#25"
summary: "as built (#25): the Guided · Standard switch in the hint bar under the view, following guided mode until chosen; the lines in the colour of defined sketch lines at 70 %; labels beside upright lines 4 px clear; the tests in Qt Test on the sketches they build"
pins: [definition@0.4.6]
from: cb489e7bf6b9
to: 4d154b00ad6b
---

## Clauses

@ E4 edit
~ Dimension label | Guided: a pill such as "r_corner = [-R12";-]{+R12 mm";+} Standard: plain text "R12"{+ on a white halo, "2X R12" for an equal group+} | double-click edits; drag moves the label, also away from its line; its place beside the dimension is saved in the project
@ E6 edit
~ Dimensions switch | Guided · Standard, [-at-]{+two small buttons in+} the [-bottom-]{+hint+} [-left-]{+bar after the switch+} of the [-viewport-]{+marks, while a sketch is open+} | changes every label at [-once;-]{+once, and the sketches opened afterwards;+} saved for this member

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -17,7 +17,2 @@
     Area(width: 42, height: 26).position(x: 284, y: 142).id("E5")
-    HStack(spacing: 6) {
-      HStack(spacing: 6) { Text("Dimensions"); HStack(spacing: 0) { PushButton("Guided", checked: true); PushButton("Standard") } }.padding(4).background(.surface).border(.separator).cornerRadius(3).id("E6")
-      Callout(6)
-    }
-    .position(x: 150, y: 652)
     OtherState(caption: "Next: after the click", width: 232) {
@@ -41,2 +36,4 @@
   ShowToggle()
+  HStack(spacing: 2) { PushButton("Guided", checked: true); PushButton("Standard") }.id("E6")
+  Callout(6)
 } right: {
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Built (#22, #24): the tool with its ghost, the four angles, the value field on the label, the lines and arrows, moving a label, and the whole menu. Labels are in the Guided style, a pill. The tag on the other members of an equal group (E5), the Standard style and its switch (E6, I4) belong to R-SKT-033 and come with issue 25.
+Built (#22, #24, #25): the tool with its ghost, the four angles, the value field on the label, the lines and arrows, moving a label, and the whole menu. Since #25 both styles: Guided with pills, the letter of an equal group in a ring at its arc's centre and the = A tags (E5); Standard as on a drawing, with a count such as "2X R12" and the parameter on hover. The switch (E6) is two small buttons in the hint bar under the view rather than a box over its bottom left corner, so it covers nothing of the sketch; until the member chooses, it follows guided mode (I4).
 
```
