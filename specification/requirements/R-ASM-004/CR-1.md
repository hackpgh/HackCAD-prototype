---
id: R-ASM-004.CR-1
target: R-ASM-004
kind: correction
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them"
from: 1899b39b9b81
to: 23eec3a055ad
---

## Clauses

@ C5 edit
~ A-ASM-1 MUST, when no solution exists, leave all parts where they are and name [-the smallest-]{+a+} set of joints that contradict each [-other.-]{+other of which none can be left out.+}
@ C8 replace
- A-ASM-1 MUST refuse picks that cannot form the joint.
+ A-ASM-1 MUST refuse picks that cannot form the joint: at least one of the two has to be a line, a flat face or a point that suits the type, and only a fixed joint takes two whole parts.
@ C10 edit
~ A-ASM-1 MUST keep one part of the [-assembly-]{+assembly, and one of every sub-assembly,+} still: the first one inserted, unless the member chooses another.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5,8 +5,8 @@
 - The assembly solver must find, for chains and closed loops, the solution nearest to the current position, and must not jump to a mirrored solution.
-- The assembly solver must, when no solution exists, leave all parts where they are and name the smallest set of joints that contradict each other.
+- The assembly solver must, when no solution exists, leave all parts where they are and name a set of joints that contradict each other of which none can be left out.
 - The assembly solver must report joints that repeat what others already fix as "not needed", and must not treat them as an error when they agree.
-- The assembly solver must refuse picks that cannot form the joint, and must say which geometry it needs.
-- The assembly solver must keep one part of the assembly still: the first one inserted, unless the member chooses another.
+- The assembly solver must refuse picks that cannot form the joint, and must say which geometry it needs. At least one of the two picks has to be a line, a flat face or a point that suits the type; the other may be a whole part. Two whole parts make only a fixed joint.
+- The assembly solver must keep one part of the assembly, and one of every sub-assembly, still: the first one inserted, unless the member chooses another.
 
-**Rationale.** The joints and their descriptions are from SRC-18#p27. Fixed is the name that members see; SRC-15#p17 calls it fastened. A silent jump to a mirrored solution is the most confusing failure of such solvers. The tolerances are assumed.
+**Rationale.** The joints and their descriptions are from SRC-18#p27. Fixed is the name that members see; SRC-15#p17 calls it fastened. A silent jump to a mirrored solution is the most confusing failure of such solvers. The tolerances are assumed. Finding the smallest of all sets would mean trying every combination of joints; a set of which none can be left out says the same to a member, and is found by leaving out one joint after the other.
 
```
