---
id: R-CAM-036.CR-5
target: R-CAM-036
kind: revision
version: pending
date: 2027-01-01
issue: 125
summary: "After a review (#125): small openings get the tabs that fit, cuts that do not go through are named, and nothing is cut where the place of the copper is not known"
from: 32c8f7ce9ac0
to: 5867bedb1e6a
---

## Clauses

@ C13 insert after C12
+ A-CAM-1 MUST lower the number of tabs that nobody typed to what finds room, and name with its place a piece that is left without tabs.
@ C14 insert after C13
+ A-CAM-1 MUST name every hole, opening and outline that does not go through the board, before the files are written.
@ C15 insert after C14
+ A-CAM-1 MUST hold back holes, openings and the outline of a board with copper when it cannot be worked out where the copper lies.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Small openings, blind cuts and copper that is not known
+verifies: [C13, C14, C15]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** boards with square openings of 3, 4, 5 and 6 mm and a bit of 1.5875 mm; a job with a typed depth less than the board's thickness; and a board whose body was changed in Model while its isolation is switched off.
+
+**When** their jobs are made and posted.
+
+**Then** the small openings get the tabs that fit, and a piece that is left without tabs is named with its place (at 3 mm no piece is left); the notes name each cut that does not go through; the changed board gives no file, and the reason says that nobody knows whether the cut goes into copper.
--- a/prose.md
+++ b/prose.md
@@ -13,4 +13,7 @@
 - The toolpath engine must cut an opening inside the board after the holes and before the outline, with tabs of the same size as those of the outline, so that the piece inside does not come loose under the bit.
+- The toolpath engine must lower the number of tabs that nobody typed to what finds room, and must name with its place a piece that is left without tabs.
+- The toolpath engine must name every hole, opening and outline that does not go through the board, before the files are written.
+- The toolpath engine must hold back holes, openings and the outline of a board with copper when it cannot be worked out where the copper lies, for example after the body of the board was changed in Model.
 
-**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring is read at the middle of its line (#442). No board has been milled yet.
+**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring is read at the middle of its line (#442). A hole that stays blind is named and not refused, as a member may want it. Until a review (#125), a small opening blocked the whole job because its four tabs did not fit. No board has been milled yet.
 
```
