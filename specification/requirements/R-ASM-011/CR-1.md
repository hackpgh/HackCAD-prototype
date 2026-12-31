---
id: R-ASM-011.CR-1
target: R-ASM-011
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): the assembly solver solves the constraints together with joints and links, not the sketch solver; the part picked first moves; a contradiction also names joints"
from: affeb4a4b341
to: fd5d2410a772
---

## Clauses

@ meta.constrained_by
- [A-ASM-1, A-SOLV-1]
+ [A-ASM-1]
@ C2 edit
~ [-A-SOLV-1-]{+A-ASM-1+} MUST solve them {+together with the joints and links of the same assembly, +}with each part{+ that no joint holds+} as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
@ C4 replace
- A-ASM-1 MUST move the part with it.
+ A-ASM-1 MUST move the part with it; of a new constraint the part that is picked first moves, and the part that stays still MUST NOT move.
@ C7 edit
~ A-ASM-1 MUST show the sketches' conflict card with the constraints {+and joints +}in [-words.-]{+words, and say what each choice removes.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,7 +1,7 @@
-**Requirement.** Whole parts take the constraints that sketches have. They are solved by the sketch solver, with each part as one rigid shape on a plane.
+**Requirement.** Whole parts take the constraints that sketches have. They are solved by the solver of the joints, together with these, so a part can have a joint and constraints at the same time. A part that only constraints hold is one rigid shape on a plane.
 
 - The assembly solver must offer centre on, concentric, distance, align (horizontal or vertical), equal spacing, symmetric, angle and lock position, between parts, or between a part and a face, edge or opening.
-- The sketch solver must solve them with each part as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
-- The assembly solver must keep constraints when their target moves or changes size, and must move the part with it.
-- The assembly solver must refuse a constraint that contradicts others, must leave all parts in place when it refuses one, and must show the sketches' conflict card with the constraints in words.
+- The assembly solver must solve them together with the joints and links, with each part that no joint holds as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
+- The assembly solver must keep constraints when their target moves or changes size, and must move the part with it. The part that is picked first moves; the part that stays still never does.
+- The assembly solver must refuse a constraint that contradicts others, must leave all parts in place when it refuses one, and must show the sketches' conflict card with the constraints and joints in words and what each choice removes.
 - The assembly solver must mark a constraint whose target no longer exists, keep the part where it is, and offer to pick again.
@@ -10,3 +10,3 @@
 
-**Rationale.** One language for sketches and parts, solved by PlaneGCS (SRC-15#p46, SRC-28#p19). Automatic layout and Place from case build on this later. The 50 parts and 100 constraints are assumed; the 16 ms is the sketch budget in SRC-15#p57.
+**Rationale.** One language for sketches and parts (SRC-28#p19). SRC-15#p46 proposed the sketch solver for it. As built the joint solver does it (#105): PlaneGCS works in one plane and knows no joints, so two solvers in turn could undo each other's work, and a contradiction between a joint and a constraint could not be named. Automatic layout and Place from case build on this later. The 50 parts and 100 constraints are assumed; the 16 ms is the sketch budget in SRC-15#p57.
 
```
