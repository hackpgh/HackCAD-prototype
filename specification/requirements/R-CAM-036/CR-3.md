---
id: R-CAM-036.CR-3
target: R-CAM-036
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
from: c4c49193757e
to: 4728215a3827
---

## Clauses

@ C10 insert after C9
+ A-CAM-1 MUST name every hole that has no copper on either side, with its place, and MUST NOT block the job for it.
@ C11 insert after C10
+ A-CAM-1 MUST say for a board with copper on both sides and holes that the holes are not plated, so that the sides have to be joined by hand.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Holes without copper
+verifies: [C10, C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a board with a pad and a hole on each side and two 3 mm holes for screws at (5, 25) and (35, 25).
+
+**When** it is imported.
+
+**Then** both screw holes are named with their places and the job can be made; the note says that the holes are not plated, and it is absent when only the top has copper.
--- a/prose.md
+++ b/prose.md
@@ -10,4 +10,6 @@
 - The toolpath engine must name a hole that cuts more than 0.02 mm into copper that is not its own pad, with its place, and treat it as a finding that blocks posting.
+- The toolpath engine must name every hole that has no copper on either side, with its place, and must not block the job for it: a hole for a screw is right that way, a hole for the leg of a part is not.
+- The toolpath engine must say for a board with copper on both sides and holes that the holes are not plated, so that the sides have to be joined by hand.
 
-**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. No board has been milled yet.
+**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Cut-outs inside the board get no tabs and are cut before the holes are drilled (#441), and a hole drawn as a wide ring is read at the middle of its line (#442). No board has been milled yet.
 
```
