---
id: F-FEAT-3
title: Fillet and chamfer edge groups
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 3
requires: [F-FEAT-2, F-HIST-2]
source: [SRC-15#p16, SRC-15#p40, SRC-15#p61, SRC-16#p11, SRC-18#p24, SRC-18#p33, SRC-19#p14, SRC-22#p8, SRC-24#p6, SRC-25#p10]
hash: 0d5ce4711522
pins: [definition@0.4.4]
---

G1: A member rounds or bevels many edges in one step, with a few named sizes, and gets clean corners.
C1: One fillet or chamfer step holds edges in lettered groups, each with its own value; a group can be set the same as another group or to a parameter (Must, FT-5).
C2: Edges that meet smoothly are picked together, and this can be switched off to pick one edge (Must, FT-2).
C3: All inside corners of a body can be picked at once.
C4: A chamfer is set by one equal distance, by two distances, or by a distance and an angle, and can be flipped (Must, FT-5).
C5: Where rounds of different sizes meet, the member can choose a smooth blend instead of a pinched corner.
C6: When a fillet cannot be built, HackCAD suggests a size that works, or a chamfer.
AC1: Rounding the case with 6 mm on the top loop and 4 mm on the bottom loop is one step with two groups, and each value stays editable (UC-1) (SRC-19#p14, step 11).
AC2: Picking inside corners on the ribbed plate selects every rib root as group A at 3 mm; the rib tops are group B at 1.5 mm (UC-1) (SRC-22#p8, step 6).
AC3: A 12 mm round over the 8 mm corners of the toaster with a smooth blend gives four corner patches with no visible edge where they join the rounds (UC-1) (SRC-24#p6, step 5).
AC4: A chamfer of 11 mm at 45° under the label tab gives an underside that slopes at 45° (UC-2) (SRC-25#p10, step 9).
AC5: Setting group B the same as group A makes B follow every later change of A (UC-1).
AC6: A radius that is too large names the edge and offers the largest size that works (UC-1) (SRC-16#p11).
<!-- file: prose.md -->
**Problem.** Rounding is the step that fails most often in kernels like Open CASCADE, and the one that breaks most when the model changes. Members also end up with dozens of fillet steps, each with its own number.

**Change.** One step holds all edges, sorted into groups A, B, C, each with one value or parameter. Picking one edge takes the whole smooth chain. Chamfers can be set by distance and angle, so an underside that prints without supports is one entry. Corners where different rounds meet can be blended smoothly. When a round cannot be built, HackCAD names the edge and offers a size that fits, or a chamfer.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Round edges in groups
---

**Actor:** a member finishing a part.

**Precondition:** a solid with edges to round.

**Goal:** give several sets of edges their own radius in one step.

**Outcome:** all edges are rounded; changing a group's value changes all its edges.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Bevel an edge to an exact slope
---

**Actor:** a member designing for printing without supports.

**Precondition:** a solid with an overhanging edge.

**Goal:** set the slope directly.

**Outcome:** the edge is bevelled at the typed distance and angle.
