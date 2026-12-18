---
id: R-FEAT-007.CR-1
target: R-FEAT-007
kind: revision
version: 0.12.4
date: 2026-12-18
issue: "#30"
summary: "as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools"
from: 79a8b79b3c8f
to: 4b981869afd9
---

## Clauses

@ C2 edit
~ A-EVAL-1 MUST match the start points of the profiles so that the sum of the distances between matching points is [-smallest, and let the member move each match.-]{+smallest.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A loft blends two or more closed profiles on different planes into one solid, in the order of the list. Each profile appears exactly in the result. HackCAD chooses matching points so that the shape does not twist; the member can drag them. Optional guide curves shape the sides and must touch every profile. Two neighbouring profiles in one plane, a guide that misses, or a shape that crosses itself are refused. The list can be reordered from the keyboard. New body, Join, Cut and Intersect work as for Extrude.
+**Requirement.** A loft blends two or more closed profiles on different planes into one solid, in the order of the list. Each profile appears exactly in the result. HackCAD chooses matching points so that the shape does not twist; the member cannot move them yet (as built, #30). Optional guide curves shape the sides and must touch every profile. Two neighbouring profiles in one plane, a guide that misses, or a shape that crosses itself are refused. The list can be reordered from the keyboard (Alt+Up and Alt+Down). As built (#30) guide curves are in the project file and the core; the Loft panel does not offer them yet. New body, Join, Cut and Intersect work as for Extrude.
 
```
