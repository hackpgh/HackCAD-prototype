---
id: R-CAM-020.CR-3
target: R-CAM-020
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the G-code files exist, so the CAM tab offers them, their moves between the cuts are simulated, and posting asks for the grip"
from: 1e87fea8e16c
to: 31a2771a9845
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -18,3 +18,3 @@
 
-**As built.** The simulation runs in the core on the processor alone, on a field of heights with cells of 0.1 mm, and starts from the blank that the earlier setups leave. A click on a point, a drill or a bit with a slope is taken with its real shape. When the memory for the cells would pass 3 GiB the run fails as "not simulated". Values that nobody published are **assumed**, and the result names them: a holder 35 mm wide, 400 mm/s² where the machine profile gives no acceleration, and 118° for the point of a drill. What it cannot know is listed with every result: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, a zero that is set wrong, and clamps that nobody placed. The moves that a G-code program adds, such as those before the first cut, are not among the moves that are checked (#96). Jobs with two sides (#94): every setup is simulated on the blank as it lies after the turn of R-CAM-018, with the pin holes in it. The pins stand in every setup after the one that drills them, unless the blank stays as it lies. Nobody can measure how far a pin really stands out, so the result says which height was counted, and names a blank that nothing holds in its place.
+**As built.** The simulation runs in the core on the processor alone, on a field of heights with cells of 0.1 mm, and starts from the blank that the earlier setups leave. A click on a point, a drill or a bit with a slope is taken with its real shape. When the memory for the cells would pass 3 GiB the run fails as "not simulated". Values that nobody published are **assumed**, and the result names them: a holder 35 mm wide, 400 mm/s² where the machine profile gives no acceleration, and 118° for the point of a drill. What it cannot know is listed with every result: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, a zero that is set wrong, and clamps that nobody placed. The moves that a G-code file adds between the cuts, up, across and down, are among the moves that are checked (#96). What the member does at a stop, and the way to the zero before the first move, are not. Jobs with two sides (#94): every setup is simulated on the blank as it lies after the turn of R-CAM-018, with the pin holes in it. The pins stand in every setup after the one that drills them, unless the blank stays as it lies. Nobody can measure how far a pin really stands out, so the result says which height was counted, and names a blank that nothing holds in its place.
 
```
