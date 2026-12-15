---
id: R-VIEW-014.CR-2
target: R-VIEW-014
kind: revision
version: 0.9.0
date: 2026-12-15
issue: "#163"
summary: "view buttons as one row of icons under the corner widget, with tooltips (SRC-35, #163)"
from: 413b2249bff4
to: 584851bdc4d1
---

## Clauses

@ C2 edit
~ A-UI-1 MUST show a switch button [-under-]{+in+} the [-corner-]{+icon+} [-widget,-]{+row of R-VIEW-015, named+} "Show axes" or "Show view cube", that swaps the two and stores the choice in the member's profile at once (R-TYPE-009).

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,2 +10,2 @@
 **When** the corner is looked at; "Show axes" is clicked; the project is closed and another opened; the axis widget is drawn from the isometric view and from the front view.
-**Then** the cube shows first; after the click the axis widget shows in its place and the button reads "Show view cube"; the member's profile holds the choice at once and the other project shows the axes; from the front view the Z ball is straight above the centre, the X ball to the right, and the Y ball hidden behind or drawn under the centre, with the colours and sizes of C3; and the six balls and the switch button are reached by Tab with names such as "X: Right view".
+**Then** the cube shows first; after the click the axis widget shows in its place and the button is named "Show view cube"; the member's profile holds the choice at once and the other project shows the axes; from the front view the Z ball is straight above the centre, the X ball to the right, and the Y ball hidden behind or drawn under the centre, with the colours and sizes of C3; and the six balls and the switch button are reached by Tab with names such as "X: Right view".
```
