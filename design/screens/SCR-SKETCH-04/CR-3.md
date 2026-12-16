---
id: SCR-SKETCH-04.CR-3
target: SCR-SKETCH-04
kind: correction
version: 0.8.9
date: 2026-12-16
issue: "#24"
summary: "as built (#24): the Dimension tool is usable; the menu, the keys, Esc, the units of labels and three decimal places in inches as the app shows them"
pins: [definition@0.4.3]
from: 5764eb112ec0
to: cb489e7bf6b9
---

## Clauses

@ E1 edit
~ Ghost dimension | follows the mouse after the first click | [-shows-]{+dashed lines, arrows and label of+} the kind it would [-place-]{+place,+} [-and-]{+with+} its present [-value-]{+value; the hint bar names the kind and what else can be clicked+}
@ E4 edit
~ Dimension label | Guided: a pill such as "r_corner = R12"; Standard: plain text "R12" | double-click edits; drag moves the [-label-]{+label,+} [-along-]{+also away from+} its {+line; its place beside the +}dimension [-line-]{+is saved in the project+}
@ E7 edit
~ Context menu on a label |{+ Make parameter…, Use one parameter ▸, Change r_corner…, Change size…, Show uses ▸,+} Flip to 75°, Flip to 255°, Switch R / Ø, Make [-parameter, Use one parameter, Make -]reference or Make driving, Remove | {+Flip, Switch and Change r_corner +}only [-the-]{+where+} [-entries-]{+they apply; another entry+} that [-apply-]{+cannot be used is greyed and says why; each is one undo step+}
@ S1 edit
~ state driving: a typed number → ink [-text-]{+text, without a unit: "105"+}
@ S2 edit
~ state parameter or formula: → purple "height = [-105",-]{+105 mm",+} or purple [-"= width-]{+"width+} / [-2"-]{+2+} [-with-]{+=+} [-its-]{+52.5+} [-value-]{+mm"+}
@ I3 edit
~ a distance to a slot goes to its centre line; [-clicking-]{+Ctrl and a click on+} an edge of the [-slot-]{+slot, or an edge selected before the tool starts,+} measures to that edge{+ (⌘ on a Mac)+}
@ I5 insert after I4
+ Esc goes back one step at a time: the value field, what was clicked, the tool; a press elsewhere uses what is typed as Enter does, and a wrong value keeps the field open
@ I6 insert after I5
+ by keyboard: Tab goes from label to label, F2 types, Alt with an arrow key moves the label, the menu key opens its menu, Delete removes the dimension

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -29,3 +29,3 @@
         VStack(alignment: .leading, spacing: 0) {
-          MenuRow(text: "Flip to 75°", on: true); MenuRow(text: "Flip to 255°"); Divider(); MenuRow(text: "Make parameter"); MenuRow(text: "Use one parameter"); Divider(); MenuRow(text: "Make reference"); MenuRow(text: "Remove")
+          MenuRow(text: "Make parameter…", on: true); MenuRow(text: "Use one parameter ▸"); Divider(); MenuRow(text: "Change size…"); MenuRow(text: "Show uses ▸"); Divider(); MenuRow(text: "Flip to 75°"); MenuRow(text: "Flip to 255°"); MenuRow(text: "Make reference"); MenuRow(text: "Remove")
         }
@@ -38,3 +38,3 @@
 } hint: {
-  Label("Click two lines · move into the angle you want · type a value or =name")
+  Label("Angle 105°: move into the corner that you mean, and click")
   Spacer()
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
-Built so far (#22), on the sizes that the drawing tools make: the purple name and its uses on hover (S2), and the menu of a label with Make parameter…, Use one parameter ▸, Change r_corner… (all its uses), Change only this size…, Show uses ▸ and Remove rule. Several sizes are chosen with Shift. An entry that cannot be used is disabled and says why. A double-click opens a small dialog with the value field under the label; typing on the label itself, placing and moving labels, the two styles, Flip, Switch R / Ø and Make reference or driving come with the Dimension tool (issue 24).
+Built (#22, #24): the tool with its ghost, the four angles, the value field on the label, the lines and arrows, moving a label, and the whole menu. Labels are in the Guided style, a pill. The tag on the other members of an equal group (E5), the Standard style and its switch (E6, I4) belong to R-SKT-033 and come with issue 25.
+
+A field that opens after placing holds the present value with its unit, so Enter alone keeps it. One that opens on a double-click holds what was typed before. "Make parameter" and "Use one parameter" still ask in their own dialogs (DLG-PARAM-01), as a new name needs more than a value.
```
