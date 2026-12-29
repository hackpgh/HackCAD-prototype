---
id: R-CAM-008.CR-1
target: R-CAM-008
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: 15a9011357ad
to: 1b84a57b8f98
---

## Clauses

@ C5 edit
~ A-CAM-1 MUST state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in [-proud.-]{+proud when the diameter of the screw hole is given, and 0.03 in is said when it is not.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 - The toolpath engine must offer as substitutes only tools that can make the cut without removing material outside the shape allowed by the hole or pocket, and must mark the one with the smallest effect as the safe choice.
-- The toolpath engine must state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud.
+- The toolpath engine must state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud when the diameter of the screw hole is given, and 0.03 in is said when it is not.
 - The toolpath engine must not change a tool without the member's action.
```
