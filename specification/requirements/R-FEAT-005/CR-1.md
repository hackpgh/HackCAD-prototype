---
id: R-FEAT-005.CR-1
target: R-FEAT-005
kind: revision
version: 0.12.4
date: 2026-12-18
issue: "#30"
summary: "as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools"
from: a0e0c1cf061d
to: ef8d0a0ff6cd
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST revolve one or more closed regions [-around-]{+of+} a sketch [-line,-]{+around+} a [-straight-]{+line+} [-edge-]{+of that sketch+} or [-an-]{+one+} [-axis-]{+of its two axes+} by more than 0° and up to 360°.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A closed profile is turned around a line by up to 360°. The line can be a sketch line, a straight edge or an axis, and must lie in the plane of the profile. The profile may touch it, which gives a solid middle, but not cross it. New body, Join, Cut and Intersect work as for Extrude; Intersect with a square blank leaves a turned leg square where the profile is wider than the blank. If the sketch has exactly one construction line, it is taken as the axis.
+**Requirement.** A closed profile is turned around a line by up to 360°. The line is a line of the profile's sketch, often a construction line, or one of the sketch's two axes, so it always lies in the plane of the profile; a straight edge of a body cannot be picked yet (as built, #30). The profile may touch it, which gives a solid middle, but not cross it. New body, Join, Cut and Intersect work as for Extrude; Intersect with a square blank leaves a turned leg square where the profile is wider than the blank. If the sketch has exactly one construction line, it is taken as the axis.
 
```
