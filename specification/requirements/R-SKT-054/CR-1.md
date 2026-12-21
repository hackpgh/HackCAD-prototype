---
id: R-SKT-054.CR-1
target: R-SKT-054
kind: correction
version: 0.20.2
date: 2026-12-21
issue: "#298"
summary: "as built (#298): the origin planes come back while a new place is asked for the open sketch, because they are what can be clicked (C4, TC-3)"
from: 2181901e0fb9
to: be509674d4ab
---

## Clauses

@ C4 edit
~ A-REND-1 MUST NOT draw an origin plane, the rectangle of a selected sketch or the ground grid while a sketch is open, so that the grey reference planes are the only part of the origin's drawing left [-out.-]{+out; while another face or plane is asked for the open sketch (SCR-SKETCH-01.S7) the origin planes MUST be there, as they can be clicked.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,4 +10,4 @@
 
-**When** the bodies are hidden with the switch of R-SKT-048, and shown again, and Project is started.
+**When** the bodies are hidden with the switch of R-SKT-048, and shown again, Project and From part are started, and then another face is asked for the sketch.
 
-**Then** the lines of C1 to C3 are in the view in every case at 1.5 px (3 px at 200 %), and no layer is an origin plane, a selected sketch's rectangle or the ground grid.
+**Then** the lines of C1 to C3 are in the view in every case at 1.5 px (3 px at 200 %), and no layer is an origin plane, a selected sketch's rectangle or the ground grid; the origin planes are there only while the face is asked for, and again when no sketch is open in a project without bodies.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** While a sketch is open the axes stay in the view. The sketch's own x and y run through its origin across the whole view; where the X, Y or Z line of the project's origin lies in the sketch's plane it is drawn too, in its own colour: X red, Y green, Z blue. On the Top plane the sketch's axes are the X and Y lines, on the Front plane X and Z, on the Right plane Y and Z. A line that crosses the plane is only the origin mark. The grey reference planes, the rectangle of a selected sketch and the ground grid stay out of an open sketch.
+**Requirement.** While a sketch is open the axes stay in the view. The sketch's own x and y run through its origin across the whole view; where the X, Y or Z line of the project's origin lies in the sketch's plane it is drawn too, in its own colour: X red, Y green, Z blue. On the Top plane the sketch's axes are the X and Y lines, on the Front plane X and Z, on the Right plane Y and Z. A line that crosses the plane is only the origin mark. The grey reference planes, the rectangle of a selected sketch and the ground grid stay out of an open sketch, also in a project without bodies. Only while the member picks a new place for the open sketch do the planes come back, because they can be clicked.
 
```
