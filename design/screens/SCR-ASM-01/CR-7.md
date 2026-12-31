---
id: SCR-ASM-01.CR-7
target: SCR-ASM-01
kind: revision
version: pending
date: 2026-12-30
issue: 104
summary: "as built (#104): the toolbar has Explode, Interference and Print BOM, and the process chips above the assembly tree say what they do to sub-assemblies"
pins: [definition@0.12.4]
from: 0be8b3ccb34e
to: 17d8afe80fe3
---

## Clauses

@ E1 edit
~ Assembly toolbar | fixed | Insert, New sub-assembly, Open, Dissolve, Export assembly, Joint, [-Links;-]{+Links, Explode, Interference, Print BOM;+} later also Position, [-Motion, Explode, Interference, Print BOM-]{+Motion+}
@ E6 edit
~ Process filter | chips | [-Row-]{+"Show"+} [-of-]{+and+} [-chips-]{+a chip for each process that a placed part has,+} above the tree; several can be on, and "Showing 12 of 31" appears beside [-them.-]{+them+} [-Not-]{+while+} [-built-]{+one+} [-yet-]{+is;+} [-(#104)-]{+a sub-assembly with such parts is unfolded in the tree and says "Frame · 6 of 6 parts"; the view and the choice stay as they are+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-Placing, grouping, moving, the joints, their links and Make it move are built; positioning, motion studies, exploded view, interference, parts list and filters come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
+Placing, grouping, moving, the joints, their links, Make it move, the exploded view, the check for interference, the bill of materials and the filters are built; positioning and motion studies come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
```
