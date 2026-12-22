---
id: R-SKT-039.CR-1
target: R-SKT-039
kind: correction
version: 0.20.12
date: 2026-12-21
issue: "#61"
summary: "as built (#61): cards are list rows without hover enlarging or dragging; Use here sits under the list, Linked grey until linked copies are built; the placement handles are an Anchor list, Rotate 90°, Mirror and OK in the hint row, A takes the next anchor; Tags… gives tags; no search box entry; mockup and canvas as built"
from: 3d04487e1330
to: a92720e13fab
---

## Clauses

@ C2 edit
~ A-UI-1 MUST let the member pick the anchor of the copy: its origin, a [-named -]point of it, or the centre of one of its circles or {+arcs or +}of its [-outline.-]{+outline, from the list Anchor or with A.+}
@ C3 edit
~ A-UI-1 MUST show the copy as a ghost that follows the pointer by its anchor and snaps to [-points,-]{+the+} [-edges-]{+face's edges, the ends of their pieces, its centre+} and [-centres-]{+its+} [-of the face.-]{+origin.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,6 +8,6 @@
 
-**Given** a sketch with holes at (0,0), (31,0) and (0,10), a 100 × 100 face with its origin at its centre, and the first hole as anchor.
+**Given** a sketch with holes at (0,0), (31,0) and (0,10) on the top of a 100 × 100 × 10 block whose middle is (50, 50), and the first hole as anchor (the first in the list Anchor).
 
-**When** Use here ▸ Copy, the face is clicked, R is pressed once and M once, the pointer goes to the face's centre, and Enter is pressed.
+**When** Use here ▸ Copy, the face is clicked, R is pressed once and M once, the pointer goes near the face's middle and snaps to it, and Enter is pressed.
 
-**Then** the new sketch on that face has holes at (0,0), (0,31) and (10,0).
+**Then** the new sketch on that face has holes at (0,0), (0,31) and (10,0) from the face's middle.
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,3 +10,3 @@
 
-**When** the source's spacing becomes 40, and then one hole of the copy is deleted.
+**When** the source's spacing becomes 40, and then one hole of the copy is taken away with Trim.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,3 +10,3 @@
 
-**When** its rotation is set to 180° and its position to (10, −5), and the file is saved and reopened.
+**When** its rotation is set to 180° and its position to (10, −5) with the command place_copy (no screen changes a placement yet), and the file is saved and reopened.
 
```
