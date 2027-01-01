---
id: R-CAM-036.CR-2
target: R-CAM-036
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: A board with copper on the bottom alone is turned over, and a hole that cuts a trace that is not its own blocks posting, as built (#100)
from: 3e537760b8e3
to: c4c49193757e
---

## Clauses

@ meta.design
- [SCR-CAM-05.E2]
+ [DLG-CAM-07.E4, SCR-CAM-05.E2]
@ C8 insert after C7
+ A-CAM-1 MUST turn a board with copper on the bottom alone over for its one setup, and order it like a single-sided board.
@ C9 insert after C8
+ A-CAM-1 MUST name a hole that cuts more than 0.02 mm into copper that is not its own pad, with its place, and treat it as a finding that blocks posting.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Night light
-verifies: [C1, C4, C7]
+verifies: [C1, C4, C7, C8]
 ---
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: Missing drill and tight edge
-verifies: [C4, C5, C6]
+verifies: [C4, C5, C6, C9]
 ---
@@ -8,3 +8,3 @@
 
-**Given** a board with a 1.3 mm hole, no drill nearer than 1.5 mm, and a trace 0.1 mm from the edge.
+**Given** a board with a 1.3 mm hole, no drill nearer than 1.5 mm, and a trace 0.1 mm from the edge; and a board whose 1.5 mm hole cuts 0.05 mm into a trace that is not its own.
 
@@ -12,2 +12,2 @@
 
-**Then** the drilling operation "needs a bit" and names 1.5 mm, and the outline reports the trace and the 0.1 mm.
+**Then** the drilling operation "needs a bit" and names 1.5 mm, and the outline reports the trace and the 0.1 mm; the hole in the second board is named and posting is blocked.
--- a/prose.md
+++ b/prose.md
@@ -8,4 +8,6 @@
 - The toolpath engine must drill 0.5 mm into the spoilboard and no deeper.
+- The toolpath engine must turn a board with copper on the bottom alone over for its one setup, and order it like a single-sided board.
+- The toolpath engine must name a hole that cuts more than 0.02 mm into copper that is not its own pad, with its place, and treat it as a finding that blocks posting.
 
-**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed.
+**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. No board has been milled yet.
 
```
