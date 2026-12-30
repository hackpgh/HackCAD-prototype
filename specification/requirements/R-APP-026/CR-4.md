---
id: R-APP-026.CR-4
target: R-APP-026
kind: correction
version: pending
date: 2026-12-30
issue: "#352"
summary: "as built (#352): the edges of tick boxes, radio buttons and fields have at least 3:1 in every theme, with and without the focus"
from: 04632a1b54f7
to: 4dbfb67bad8b
---

## Clauses

@ C8 insert after C7
+ A-UI-1 MUST draw the edge of every enabled tick box, radio button and field at 3:1 or more to the ground it stands on, with and without the keyboard focus, in every theme.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Boxes and fields can be seen
+verifies: [C8]
+---
+
+Qt Test, shell.
+
+**Given** the three themes at 100 % and 200 %, and controls that are not ticked or empty: a tick box, a radio button, a group that can be ticked, a text field, a drop-down and a number field, each on the colour of the window, of a list, of every other row and of the 3D view; rows of a list with a box, selected and not; entries of a menu with a box, one of them under the pointer.
+**When** each is drawn without the focus, and the controls and rows also with the keyboard focus, and the pixels at its edge are read.
+**Then** the edge has a contrast of 3:1 or more to the ground beside it, for the controls on each of the four sides.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The interface scales from 100 to 200 % in steps of 25 % (steps assumed), in addition to the system's scaling and without a restart. At 200 % in the smallest window, 1280 × 800, everything can still be reached and no text is cut off. The themes are light, dark, high contrast and "System", and the 3D view follows them. Text has a contrast of at least 4.5:1 and outlines in the view at least 3:1. Every colour state also has a shape, line style or icon: dashes for previews, a triangle for errors, open dots for free sketch lines. If the system asks for reduced motion, the camera jumps rather than turns, and playback goes in steps. Buttons are at least 24 × 24 px.
+
+**Boxes and fields.** An empty box or field is nothing but its edge (#352). In the light and the dark theme the line has the colour of quiet text, with the focus it is twice as thick and blue; in high contrast it is white, with the focus yellow. In a selected row the line has the colour of normal text; in high contrast the black box on the yellow row is what stands out. Greyed-out boxes and fields are fainter, in high contrast dotted, and are not held to 3:1. Buttons, tabs, frames of groups and sliders keep the faint lines of the style in light and dark: their words, their shade or their handle show them.
 
```
