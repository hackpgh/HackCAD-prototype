---
id: R-CAM-036.CR-4
target: R-CAM-036
kind: correction
version: pending
date: 2026-12-31
issue: 125
summary: "As built (#125): openings inside a board are cut after the holes and before the outline, with tabs; the test board with two hole sizes is no longer called the night light"
from: 4728215a3827
to: 32c8f7ce9ac0
---

## Clauses

@ C12 insert after C11
+ A-CAM-1 MUST cut an opening inside the board after the holes and before the outline, with tabs of the same size as those of the outline.
@ V1 edit
~ [-The-]{+A+} [-night light's job lists four operations,-]{+board+} with 12 holes of 0.9 mm and 30 of 1.0 [-mm.-]{+mm gives a job of four operations.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -2,3 +2,3 @@
 id: TC-1
-title: Night light
+title: One side, two hole sizes
 verifies: [C1, C4, C7, C8]
@@ -8,3 +8,3 @@
 
-**Given** the night-light board, with 0.9 and 1.0 mm drills and a 1/16 in end mill owned, in 1.6 mm stock.
+**Given** a board of 70 x 50 mm with 12 holes of 0.9 mm and 30 of 1.0 mm, with 0.9 and 1.0 mm drills and a 1/16 in end mill owned, in 1.6 mm stock.
 
--- a/prose.md
+++ b/prose.md
@@ -12,5 +12,6 @@
 - The toolpath engine must say for a board with copper on both sides and holes that the holes are not plated, so that the sides have to be joined by hand.
+- The toolpath engine must cut an opening inside the board after the holes and before the outline, with tabs of the same size as those of the outline, so that the piece inside does not come loose under the bit.
 
-**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Cut-outs inside the board get no tabs and are cut before the holes are drilled (#441), and a hole drawn as a wide ring is read at the middle of its line (#442). No board has been milled yet.
+**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring is read at the middle of its line (#442). No board has been milled yet.
 
-**Verification.** GoogleTest with the night light and the double-sided handheld board. The board milled at the space is the stage gate. The night light's job lists four operations, with 12 holes of 0.9 mm and 30 of 1.0 mm.
+**Verification.** GoogleTest with a board of the night light's size and the double-sided handheld board. The board milled at the space is the stage gate. A board with 12 holes of 0.9 mm and 30 of 1.0 mm gives a job of four operations; the night light as built has three hole sizes (R-ELEC-016).
```
