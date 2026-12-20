---
id: R-PRM-013.CR-1
target: R-PRM-013
kind: revision
version: 0.19.14
date: 2026-12-20
issue: "#46"
summary: "as built (#46): the condition sits on the Magnet holes cut that a pattern of steps repeats; replacement by another parameter; Only when on the history menu, disabled with a reason where no panel exists; Off at the moment above the row"
from: 4c2272f0631d
to: e3aad87b9119
---

## Clauses

@ C2 edit
~ A-UI-1 MUST open the panel at this row from Only when on a [-feature's-]{+step's+} right-click [-menu.-]{+menu in the history, and disable Only when, with the reason as its tooltip, on a sketch and on a step that has no panel.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,6 +8,6 @@
 
-**Given** one feature of each registered type, and the yes/no parameters magnets and lid.
+**Given** a block with a body selected, and the yes/no parameters magnets and lid.
 
-**When** each panel is opened.
+**When** every feature panel of the window is shown, and each tool (Extrude, Fillet, Chamfer, Hole, Pattern, Mirror, Combine, Shell, Draft, Split, Fits, Revolve, Sweep, Loft) is started.
 
-**Then** its last row is Condition on Always, and the choices are Always, magnets = yes, magnets = no, lid = yes, lid = no and New yes/no parameter.
+**Then** the last row before OK and Cancel is Condition on Always, and the choices are Always, magnets = yes, magnets = no, lid = yes, lid = no and New yes/no parameter.
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,4 +10,4 @@
 
-**When** Only when is chosen on the pattern and magnets = no is picked, and then magnets = yes; OK; magnets is set to no in the Parameters panel; the step is hovered.
+**When** Only when is chosen on the pattern and magnets = no is picked, and then magnets = yes; OK; magnets is set to no (edit_parameter, the command of the Parameters panel); the step is hovered.
 
-**Then** the preview loses the holes and gets them back; afterwards the step is grey in its place, and the hover text is "Off: only when magnets = yes".
+**Then** the preview loses the holes and gets them back; afterwards the step is grey in its place, and the hover text is "Off: only when magnets = yes", in the history and in the model tree.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,6 +8,6 @@
 
-**Given** the greyed pattern, and a fillet suppressed by hand.
+**Given** the greyed pattern, and an extrude suppressed by hand.
 
-**When** the pattern's panel is opened and its spacing changed; the fillet is hovered.
+**When** the pattern's panel is opened and its spacing changed; the extrude is hovered.
 
-**Then** the panel shows "Off at the moment" and keeps the new spacing; the fillet's hover text is "Suppressed".
+**Then** the panel shows "Off at the moment" and keeps the new spacing; the extrude's hover text starts with "Suppressed".
```
