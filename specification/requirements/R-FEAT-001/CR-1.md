---
id: R-FEAT-001.CR-1
target: R-FEAT-001
kind: correction
version: 0.3.3
date: 2026-12-14
issue: 4
summary: "as built (#4): the mesh tolerances are certain for round faces extruded square to the profile; more faulty input is refused; the seam of a round face is an edge"
from: d9b22165bf6a
to: c111319dad81
---

## Clauses

@ C3 edit
~ A-KERN-1 MUST turn a solid into a triangle [-mesh-]{+mesh;+} [-whose-]{+where every round face was extruded square to its profile, its+} distance from the true surface is at most a given chord tolerance and [-whose-]{+its+} neighbouring facets differ by at most a given angle.
@ C5 edit
~ A-KERN-1 MUST supply volume, surface area, bounding box and the number of faces, edges and corners of a [-shape.-]{+shape; the line where a round face closes on itself counts as an edge.+}
@ C7 insert after C6
+ A-KERN-1 SHOULD keep the same chord tolerance and angle on round faces that lean or are cut by another solid.
@ C8 insert after C7
+ A-KERN-1 MUST return an error value and no shape for a hole outside the outline or inside another hole, a direction parallel to the plane, and a number it cannot use: not finite, beyond 1 km, or a piece of outline shorter than 0.00001 mm.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Leaning and cut round faces
+verifies: [C7]
+---
+
+GoogleTest, `kernel_mesh.tolerances_hold_for_other_sizes_and_shapes`.
+
+**Given** a Ø20 cylinder that leans by 45°, with an angle of 10°, and a Ø20 pipe joined with a Ø12 pipe that crosses it, with an angle of 15°.
+
+**When** both are meshed with a chord tolerance of 0.05 mm.
+
+**Then** both meshes are closed, no two neighbouring facets of a face differ by more than the angle, and every normal points outwards.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Holes, directions and numbers that cannot be used
+verifies: [C8]
+---
+
+GoogleTest, `kernel_errors.holes_in_the_wrong_place`, `.distances_and_directions` and `.numbers_that_cannot_be_used`.
+
+**Given** an 80 × 40 mm rectangle.
+
+**When** it is extruded with a Ø10 hole beside it, with a Ø10 hole inside a Ø20 hole, along its own plane, and by a distance that is not a number.
+
+**Then** the errors are hole_outside twice, direction_in_plane and bad_input, and no shape is returned.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The kernel adapter turns a flat closed outline, which may have holes, into a solid by moving it along a direction. An open outline, one that crosses itself, or a distance of 0.001 mm or less (assumed) gives an error instead of a shape. For the screen it makes a triangle mesh and edge lines that stay within a chosen distance and angle of the true surface, and it says for every triangle and line which face or edge it belongs to, so that hovering and clicking work. It also measures volume, area, bounding box and counts, which the tests rely on. No Open CASCADE type is visible outside the adapter.
+**Requirement.** The kernel adapter turns a flat closed outline, which may have holes, into a solid by moving it along a direction. An open outline, one that crosses itself, or a distance of 0.001 mm or less gives an error instead of a shape, and so does a hole in the wrong place or a size that makes no sense. For the screen it makes a triangle mesh and edge lines that stay within a chosen distance and angle of the true surface, and it says for every triangle and line which face or edge it belongs to, so that hovering and clicking work. On round faces that lean, or that another solid cuts, the mesh can now and then be coarser than was asked; the shading hides it, because every corner carries the direction of the true surface. It also measures volume, area, bounding box and counts, which the tests rely on. No Open CASCADE type is visible outside the adapter.
 
```
