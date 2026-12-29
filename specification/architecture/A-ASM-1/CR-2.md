---
id: A-ASM-1.CR-2
target: A-ASM-1
kind: correction
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them"
from: 4cbbabce4fb5
to: 42d979bf750f
---

## Clauses

@ P2 edit
~ provides: [-`solve(assembly,-]{+`solver::solve(problem)`,+} [-joint-]{+`pull`+} [-values)`-]{+and `drive`+} — a transform for every [-instance,-]{+instance+} [-its-]{+and+} [-free-]{+the+} [-movements,-]{+values of every joint,+} or [-the-]{+a set of+} joints that [-disagree-]{+disagree; `ways` gives the free movements of every instance+}
@ P3 replace
- provides: joint suggestions from matching connectors
+ provides: joint suggestions from the connectors of a library part, and fixed joints for parts that touch

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
-**As built.** `src/core/assembly` has the instances and the sub-assemblies: `instance.h` for what the project keeps, `instances.h` for the ways to a part through the sub-assemblies, `instance_commands.cpp` for the commands and `instance_views.cpp` for the view `assembly`. The project keeps two flat lists, `instances` and `assemblies`. The bodies of a part are made once; placing it adds a turn and a shift for the view and for a STEP file, which writes each part once and names it at every place. Joints, positioning, interference, the exploded view and the bill of materials come later, so an instance stays where it is put.
+**As built.** `src/core/assembly` has the instances and the sub-assemblies: `instance.h` for what the project keeps, `instances.h` for the ways to a part through the sub-assemblies, `instance_commands.cpp` for the commands and `instance_views.cpp` for the view `assembly`. The project keeps two flat lists, `instances` and `assemblies`. The bodies of a part are made once; placing it adds a turn and a shift for the view and for a STEP file, which writes each part once and names it at every place. Positioning, interference, the exploded view and the bill of materials come later.
+
+The solver of the joints is `solver.cpp`; it knows only bodies, frames and numbers. The bodies form a tree from the one that stays still, and a body of the tree has only the free movements of its joint, so such a joint is held exactly. A joint that closes a loop gives equations between these movements. They are solved by steps of least change from where the parts stand, in small turns, with the sparse factorisation of Eigen that the sketch solver uses too. The other constraint library of the project, PlaneGCS, works in a plane and cannot hold bodies in space. Each sub-assembly is solved on its own and is one rigid body where it is placed, so its joints cannot be moved from outside. `mate.h` has what the project keeps of a joint, `mates.h` the joints at work after every command, `mate_frames.h` what a pick is good for, `touching.h` the parts that touch, and `offers.h` the suggestions. On an Apple M5 Pro a chain of 499 hinges pulled at its end takes 3.5 ms.
```
