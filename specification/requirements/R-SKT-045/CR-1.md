---
id: R-SKT-045.CR-1
target: R-SKT-045
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): a loop is named by the step it comes from; deleting a part turns links to its sketches into copies; an interface sketch lies on the face of the still part, and two copies of one part cannot have one"
from: 94d05708eca9
to: 11908719e88e
---

## Clauses

@ C1 edit
~ A-ASM-1 MUST own the interface sketch, on the [-plane-]{+face of the still part+} where the joint's two parts meet, and delete it together with the joint.
@ C2 edit
~ A-EVAL-1 MUST add the shape, extruded by the depth, to the one part, and cut the same shape from the [-other.-]{+other; a joint between two copies of one part MUST be refused with the reason, because a shape added to one would be added to both.+}
@ C8 edit
~ A-UI-1 MUST show a red ghost with the reason, and not apply the shape, when a side cannot be [-built.-]{+built or the cut would go through the part.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-The cut is larger than the shape by the fit clearance on every side, and deeper by the same amount (the extra depth is assumed). The fit is picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed. Change the shape, the depth or the fit, and both parts follow. Each part's history shows the join as a step of its own.
+The cut is larger than the shape by the fit clearance on every side, and deeper by the same amount (the extra depth is assumed). The fit is picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed in the field Per side. Change the shape, the depth or the fit, and both parts follow. Each part's history shows the join as a step of its own.
 
```
