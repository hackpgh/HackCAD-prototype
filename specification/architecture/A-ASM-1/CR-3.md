---
id: A-ASM-1.CR-3
target: A-ASM-1
kind: correction
version: pending
date: 2026-12-30
issue: "#404"
summary: "as built (#404): the solver of the joints is in three files, split by what they do; nothing changes in what it does"
from: 42d979bf750f
to: ece90231f05a
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,2 @@
 
-The solver of the joints is `solver.cpp`; it knows only bodies, frames and numbers. The bodies form a tree from the one that stays still, and a body of the tree has only the free movements of its joint, so such a joint is held exactly. A joint that closes a loop gives equations between these movements. They are solved by steps of least change from where the parts stand, in small turns, with the sparse factorisation of Eigen that the sketch solver uses too. The other constraint library of the project, PlaneGCS, works in a plane and cannot hold bodies in space. Each sub-assembly is solved on its own and is one rigid body where it is placed, so its joints cannot be moved from outside. `mate.h` has what the project keeps of a joint, `mates.h` the joints at work after every command, `mate_frames.h` what a pick is good for, `touching.h` the parts that touch, and `offers.h` the suggestions. On an Apple M5 Pro a chain of 499 hinges pulled at its end takes 3.5 ms.
+The solver of the joints is `solver.cpp` with `solver_system.cpp` and `solver_pose.h`; it knows only bodies, frames and numbers. The bodies form a tree from the one that stays still, and a body of the tree has only the free movements of its joint, so such a joint is held exactly. A joint that closes a loop gives equations between these movements. They are solved by steps of least change from where the parts stand, in small turns, with the sparse factorisation of Eigen that the sketch solver uses too. The other constraint library of the project, PlaneGCS, works in a plane and cannot hold bodies in space. Each sub-assembly is solved on its own and is one rigid body where it is placed, so its joints cannot be moved from outside. `mate.h` has what the project keeps of a joint, `mates.h` the joints at work after every command, `mate_frames.h` what a pick is good for, `touching.h` the parts that touch, and `offers.h` the suggestions. On an Apple M5 Pro a chain of 499 hinges pulled at its end takes 3.5 ms.
```
