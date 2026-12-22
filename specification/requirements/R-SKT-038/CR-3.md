---
id: R-SKT-038.CR-3
target: R-SKT-038
kind: correction
version: 0.20.12
date: 2026-12-21
issue: "#61"
summary: "as built (#61): cards are list rows without hover enlarging or dragging; Use here sits under the list, Linked grey until linked copies are built; the placement handles are an Anchor list, Rotate 90°, Mirror and OK in the hint row, A takes the next anchor; Tags… gives tags; no search box entry; mockup and canvas as built"
from: 045bc4eab622
to: 9b2f5b38175a
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** the parts Case (three sketches) and Board (two). One case sketch feeds an extrude and is shown as a reference in a board sketch; one has no uses.
+**Given** the parts Case (three sketches) and Board (two). One case sketch feeds two extrudes (reference overlays are not built yet); the others have no uses.
 
@@ -12,2 +12,2 @@
 
-**Then** there are five cards with a thumbnail, a name and a part; those two cards read "Used 2 times" and "Not used".
+**Then** there are five cards, each with a thumbnail drawn, a name and a part; the extruded sketch reads "used 2 times" and the others "not used".
```
