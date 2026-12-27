---
id: F-WOOD-8.CR-1
target: F-WOOD-8
kind: clarification
version: 0.12.3
date: 2026-12-27
issue: 371
summary: "definition audit (#371): gap and overlap limits and the played order made measurable; test fit includes bought and reference bodies"
from: ad02100fdf92
to: d811574c0357
---

## Clauses

@ AC1 edit
~ A bookshelf with a shelf 1/16 in too short reports that gap at that joint, and repairing it clears the [-report-]{+report; any distance above 0.010 in beyond the joint's fit gap, up to 2 in, between faces that a joint brings together counts as a gap+} (UC-1) (SRC-16#p20, UC-11 branch).
@ AC2 edit
~ Two parts that [-occupy-]{+share more than 0.001 in of+} the same space are reported with {+both names and +}the size of the [-overlap-]{+overlap, the largest place first+} (UC-1) (SRC-15#p11, UC-11 step 5).
@ AC4 edit
~ The exploded view shows the parts coming together one step at a time, {+1 s per step when played, +}in an order the member can [-change-]{+change; a part that can no longer go in is warned about, and the model is left unchanged+} (UC-2) (SRC-15#p11, UC-11 step 5).
@ N1 replace
- Checking bought hardware and moving parts in an assembly belongs to F-ASM-3 and F-MOT-2.
+ The test fit reports overlaps with bought and reference bodies too (F-FAB-1). The clearance report of an assembly and the check of moving parts belong to F-ASM-3 and F-MOT-2.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**Change.** Test fit looks at every joint and every pair of parts and reports gaps and overlaps with their size and place. It runs by itself after each joint, and offers to fix what it finds. The exploded view plays the build order step by step, so the member can try the glue-up before opening the bottle.
+**Change.** Test fit looks at every joint and every pair of parts and reports gaps and overlaps with their size and place. It runs by itself after each change of a project that has joints, and offers to fix what it finds. The exploded view plays the build order step by step, so the member can try the glue-up before opening the bottle.
```
