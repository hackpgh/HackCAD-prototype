---
id: R-VIEW-015.CR-1
target: R-VIEW-015
kind: correction
version: 0.9.2
date: 2026-12-15
issue: "#163"
summary: "as built (#163): tooltips keep off the row and go when what they say is no longer true"
from: e7ca6f5cf78e
to: 108ec121b360
---

## Clauses

@ C10 insert after C9
+ A-UI-1 MUST place a tooltip where it covers no button of the row, below the row or above it at the bottom of the screen, and take it away when its button is hidden, is clicked or comes to say something else.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Tooltips and names
-verifies: [C6, C7, C8]
+verifies: [C6, C7, C8, C10]
 ---
@@ -10,2 +10,2 @@
 **When** the pointer rests on each button; then each is reached with Tab; then the switch and the projection button are clicked; then a sketch is opened.
-**Then** each shows the tooltip of SCR-SHELL-06 for its state, by pointer and by keyboard, with Option on macOS and Alt elsewhere; the names are "Show axes", "Pan", "Orbit" and "Perspective", and after the clicks "Show view cube" and "Orthographic"; Tab goes through them in the order of the row after the widget; and while the sketch is open the projection button's tooltip does not name O.
+**Then** each shows the tooltip of SCR-SHELL-06 for its state, by pointer and by keyboard, with Option on macOS and Alt elsewhere; the names are "Show axes", "Pan", "Orbit" and "Perspective", and after the clicks "Show view cube" and "Orthographic"; Tab goes through them in the order of the row after the widget; and while the sketch is open the projection button's tooltip does not name O. No tooltip covers a button of the row, at the bottom of the screen either, and none is left after its button was clicked or hidden, or the widget was swapped.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a box in perspective or with parallel edges. They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same.
+**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a box in perspective or with parallel edges. They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same. It stands just under the row, so that the other pictures stay in sight, and goes when what it says is no longer true.
 
```
