---
id: R-VIEW-008.CR-1
target: R-VIEW-008
kind: correction
version: pending
date: 2026-12-28
issue: "#107"
summary: "as built (#107): the number and names in the status block; Motion once it exists; how what is in front is found"
from: 6f1354985ec6
to: bf6bda290e0d
---

## Clauses

@ C4 edit
~ A-UI-1 MUST apply this in [-Model, Assembly-]{+Model+} and {+Assembly, and in +}Motion{+ once it exists,+} in both shaded modes, and end it when the selection is cleared.
@ C5 edit
~ A-UI-1 MUST report it in the status block as "Parts in front are {+see-through: N" with their number and names, and in its pill as "N +}see-through".

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,2 +10,2 @@
 **When** the lift panel is selected.
-**Then** the front apron's fill is 12 ± 2 % and its edges are dashed; the back apron is drawn as before; the panel is solid with a blue outline; and the status block reads "Parts in front are see-through".
+**Then** the front apron's fill is 12 ± 2 % and its edges are dashed; the back apron is drawn as before; the panel is solid with a blue outline; and the status block reads "Parts in front are see-through: 1" with the name of the apron.
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,2 +10,2 @@
 **When** the view is turned to the back; the panel is clicked through the apron and dragged; the view is moved back and forth by 0.5° around the angle where the apron just covers the panel; and then empty space is clicked.
-**Then** from the back only the back apron is faded; the panel moves, not the apron; the apron changes state at most once per second; and at the end every part is as before. The same holds in Model and Motion.
+**Then** from the back only the back apron is faded; the panel moves, not the apron; the apron changes state at most once per second; and at the end every part is as before. The same holds in Model and in Assembly; Motion is not built yet.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Image checks on a small assembly.
+
+**As built (#107).** Model and Assembly fade what is in front; the workspace Motion is not built yet. A part counts as in front when it is nearer to the eye than the selection somewhere on the screen, by more than a small margin; a part that was in front keeps its state within that margin, so nothing flickers. In Assembly a placed part fades as a whole, also inside a folded sub-assembly, whose parts count one by one. The search runs beside the window, which never waits for it.
```
