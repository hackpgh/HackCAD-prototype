---
id: SCR-MODEL-05.CR-2
target: SCR-MODEL-05
kind: revision
version: 0.8.17
date: 2026-12-17
issue: "#29"
summary: "as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first"
pins: [definition@0.4.6]
from: dc594d3e7d77
to: bcb34c43e9e0
---

## Clauses

@ E6 edit
~ Operation | New body, Join, Cut, [-Intersect-]{+Intersect, in a drop-down+} | preselected from the drag direction and shown by its icon on the value.
@ I4 edit
~ Enter or OK commits and selects the new step; Esc cancels the [-tool.-]{+tool, after it has closed the properties where they lie over the view in a narrow window.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -26,7 +26,5 @@
     }
-    VStack(alignment: .leading, spacing: 5) {
-      HStack(spacing: 8) { Text("Operation:"); Callout(6) }
-      SegmentedControl(items: ["New body", "Join", "Cut", "Intersect"], selection: "New body")
+    FormLayout {
+      FormRow("Operation:") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "New body"); Callout(6) }.id("E6")
     }
-    .id("E6")
     VStack(alignment: .leading, spacing: 8) {
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One panel serves Extrude and Push-pull. On a sketch region it makes a new solid; on a face of a body it moves that face. All tools of the Model tab share its frame: fields in the right panel, the main value floating in the viewport, OK and Cancel in the same place.
+
+**As built (#29).** The panel stands in the properties; in a window narrower than 1440 px it opens over the view once something is picked, and the first Esc closes it. Regions are picked after E, or a face is selected before it; a face shows only the distance. The operation is a drop-down, small beside the other fields, and the taper a field of degrees. A step that cannot be built is taken back and its reason stands under the distance (S3, S6), without a red ghost and without the action "Turn the direction round"; a minus in the distance turns it round. The arrow and the floating value in the view (E8), the ghost (E9, S2, S4), the socket (E7) and the switch from Join to Cut by dragging (I3) are not built yet.
```
