---
id: R-SKT-011.CR-1
target: R-SKT-011
kind: revision
version: 0.8.12
date: 2026-12-15
issue: "#15"
summary: "as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver"
from: 2c15485b3da3
to: 07f1e10bac5f
---

## Clauses

@ meta.constrained_by
- [A-KERN-1, A-UI-1]
+ [A-SOLV-1, A-UI-1]
@ C1 edit
~ [-A-KERN-1-]{+A-SOLV-1+} MUST find every smallest closed region bounded by the sketch's non-construction curves, whose ends meet within 1e-6 mm.
@ C2 edit
~ [-A-KERN-1-]{+A-SOLV-1+} MUST treat a closed outline inside a region as a hole of that region and as a region of its own.
@ C3 edit
~ [-A-KERN-1-]{+A-SOLV-1+} MUST name each region from the IDs of the entities that bound it, so that the name is the same after a rebuild that keeps those entities.
@ C5 edit
~ [-A-KERN-1-]{+A-SOLV-1+} MUST report no region for an outline that crosses itself, together with the crossing point and the two entities.
@ C6 edit
~ A-UI-1 MUST circle the crossing and show "This outline crosses itself here" in the hint [-bar.-]{+bar, where it waits while a shape is being drawn.+}
@ C7 insert after C6
+ A-SOLV-1 MUST give two areas that curves divide, such as two circles that cut each other, as separate regions, and no crossing.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Curves that cut each other
+verifies: [C1, C7]
+---
+
+Framework: GoogleTest, `SketchRegions.curves_that_cut_each_other_make_the_smallest_areas`.
+
+**Given** two circles with a radius of 10 mm whose centres are 10 mm apart, and a rectangle with a line across it that goes past both edges.
+
+**When** the regions are computed.
+
+**Then** the circles give three regions, whose areas add up to what the two circles cover, the rectangle gives two, and there is no crossing.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** Whenever lines and curves close up, the enclosed area shades to show that it can be pushed or pulled into a solid. The ends must meet exactly (within 1e-6 mm, an assumed tolerance), which joined ends always do. The smallest closed areas count: a line across a rectangle gives two. A shape inside another is a hole in the outer one and a region of its own. Construction lines never bound a region.
+**Requirement.** Whenever lines and curves close up, the enclosed area shades to show that it can be pushed or pulled into a solid. The ends must meet exactly (within 1e-6 mm, an assumed tolerance), which joined ends always do. The smallest closed areas count: a line across a rectangle gives two, and two circles that cut each other give three. A shape inside another is a hole in the outer one and a region of its own. Construction lines never bound a region.
 
-A region's name comes from the items around it, so a solid made from it still finds it after sizes change. An outline that crosses itself gives no region. The crossing is circled, and the hint bar says "This outline crosses itself here".
+A region's name comes from the items around it, so a solid made from it still finds it after sizes change. An outline that crosses itself gives no region. The crossing is circled, and the hint bar says "This outline crosses itself here" as soon as no shape is being drawn. The areas follow from the curves of the sketch alone, so the sketch solver finds them, without the geometry kernel.
 
@@ -12 +12,2 @@
 - TC-4 (Qt Test): A bow tie.
+- TC-5 (GoogleTest): Curves that cut each other.
```
