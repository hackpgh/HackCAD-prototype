---
id: R-SKT-047.CR-4
target: R-SKT-047
kind: correction
version: 0.14.11
date: 2026-12-18
issue: "#250"
summary: "as built (#250): the label is drawn over everything and can be read from every side (C6); its screen-reader widget has an unseen window where the renderer draws into the window, so Qt no longer paints an empty box over it; TC-7"
from: 44a3a4042039
to: 6ba996331dd3
---

## Clauses

@ C6 edit
~ A-UI-1 MUST label the rectangle, centred under its corner nearest the bottom of the view (above it where there is no room), with the sketch's name and what it lies on, the face named in the core's words, such as "Sketch 2 · on Side 1 of Extrude 1", "Sketch 2 · on Top face of Extrude 1" or "Sketch 1 · on Front [-plane".-]{+plane", drawn over everything in the view, the planes and bodies included, so that its whole text can be read from every side.+}

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,15 @@
+---
+id: TC-7
+title: The label can be read over the planes, from every side
+verifies: [C6]
+---
+
+Framework: Qt Test.
+
+**Given** a project with only a sketch of a 40 × 24 mm rectangle on the Top plane, selected outside sketch mode, so the origin planes are drawn; in the Light, Dark and High contrast themes, at 100 % and 200 %, off the screen and in a window where the renderer draws into the window.
+
+**When** the view looks from the isometric direction and from three directions turned about it, each with the origin planes behind the label.
+
+**Then** in the picture the label's box holds text across at least three quarters of its width and almost half its height, with a contrast of at least 4.5:1 to the box; and no widget that Qt paints in the window covers the label, while screen readers still find the label "SCR-MODEL-01.E7".
+
+Test: `viewport_label_test` `readableOverThePlanes`.
--- a/prose.md
+++ b/prose.md
@@ -10,2 +10,4 @@
 
+**The label in the window (#250).** The renderer draws the label's box and text last, over everything. The view also keeps a label widget at the same place for screen readers; where the renderer draws into the window itself (macOS, Windows, Linux with X11), Qt painted that widget's place as an empty white box over the picture, and as the widget follows the camera a moment late, part of the text showed beside the box while the view turned. The widget now has a window of its own that stays unseen, as the view corner has, and the bottom view's labels likewise.
+
 **Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.
@@ -18 +20,2 @@
 - TC-6 (Qt Test): A click on the drawn sketch keeps it selected.
+- TC-7 (Qt Test): The label can be read over the planes, from every side.
```
