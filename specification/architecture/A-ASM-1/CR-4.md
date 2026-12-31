---
id: A-ASM-1.CR-4
target: A-ASM-1
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): the solver of the joints also solves the positioning constraints and finds the free directions; the sketch solver solves nothing for the assembly"
from: ece90231f05a
to: d8a2bb29f18d
---

## Clauses

@ P2 edit
~ provides: `solver::solve(problem)`, `pull` and `drive` — a transform for every instance and the values of every joint, or a set of joints that disagree; [-`ways`-]{+`free_movements`+} [-gives-]{+counts+} the free movements of every [-instance-]{+instance, and `free_ways` finds their directions+}
@ P4 replace
- provides: part positioning constraints with Placed, Partly placed and Free states
+ provides: part positioning constraints between parts and to a face, edge or opening, solved together with the joints, and the state of each part — Placed, Partly placed with its free directions, or Free — in the view `placements`
@ U4 replace
- uses A-SOLV-1 — flat placement of parts as rigid bodies
+ uses A-SOLV-1 — only the look and the words of the conflict card; it solves nothing for the assembly

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Flat placement, such as a button that must line up with a case opening, is a different problem and goes to the sketch solver with each part as a rigid body (SRC-15#p46). The result of either is a transform and a state in plain words: Placed, Partly placed or Free.
+Flat placement, such as a button that must line up with a case opening, is solved by the same solver at the same time. SRC-15#p46 proposed the sketch solver with each part as a rigid body; but that one works in one plane and knows no joints, so a part could not have both, and neither solver could name a contradiction between them. The result is a transform and a state in plain words: Placed, Partly placed or Free.
 
@@ -6,4 +6,6 @@
 
-**As built.** `src/core/assembly` has the instances and the sub-assemblies: `instance.h` for what the project keeps, `instances.h` for the ways to a part through the sub-assemblies, `instance_commands.cpp` for the commands and `instance_views.cpp` for the view `assembly`. The project keeps two flat lists, `instances` and `assemblies`. The bodies of a part are made once; placing it adds a turn and a shift for the view and for a STEP file, which writes each part once and names it at every place. Positioning, interference, the exploded view and the bill of materials come later.
+**As built.** `src/core/assembly` has the instances and the sub-assemblies: `instance.h` for what the project keeps, `instances.h` for the ways to a part through the sub-assemblies, `instance_commands.cpp` for the commands and `instance_views.cpp` for the view `assembly`. The project keeps two flat lists, `instances` and `assemblies`. The bodies of a part are made once; placing it adds a turn and a shift for the view and for a STEP file, which writes each part once and names it at every place. Interference is in `interference.cpp`, the exploded view and the bill of materials are listed on the pages of the implementation site.
 
 The solver of the joints is `solver.cpp` with `solver_system.cpp` and `solver_pose.h`; it knows only bodies, frames and numbers. The bodies form a tree from the one that stays still, and a body of the tree has only the free movements of its joint, so such a joint is held exactly. A joint that closes a loop gives equations between these movements. They are solved by steps of least change from where the parts stand, in small turns, with the sparse factorisation of Eigen that the sketch solver uses too. The other constraint library of the project, PlaneGCS, works in a plane and cannot hold bodies in space. Each sub-assembly is solved on its own and is one rigid body where it is placed, so its joints cannot be moved from outside. `mate.h` has what the project keeps of a joint, `mates.h` the joints at work after every command, `mate_frames.h` what a pick is good for, `touching.h` the parts that touch, and `offers.h` the suggestions. On an Apple M5 Pro a chain of 499 hinges pulled at its end takes 3.5 ms.
+
+Positioning constraints are called placings in the code, since "constraint" and "rule" are taken by the sketches. `placing.h` has what the project keeps of one, `placing_ends.h` the picked face, edge, opening or whole part and its place after a change, `placing_rules.h` what the solver gets and the sentences that people read, `placing_commands.h` and `placing_views.h` the commands and the view, and `placing_states.h` the states. To the solver each one is a rule: a few equations between places and turns of bodies (`solver_rules.cpp`). A part that no joint leads to gets a link of its own that lets it shift twice and turn once in the plane of its constraint. `solver_free.cpp` finds the free directions from the same equations. On an Apple M5 Pro one step of dragging takes about 5 ms with 50 parts and 100 constraints.
```
