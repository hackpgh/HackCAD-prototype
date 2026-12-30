---
id: SCR-ASM-01.CR-6
target: SCR-ASM-01
kind: correction
version: pending
date: 2026-12-30
issue: 108
summary: "as built (#108): Links in the toolbar, links in the list of joints"
pins: [definition@0.12.4]
from: 82c664bee155
to: 0be8b3ccb34e
---

## Clauses

@ E1 edit
~ Assembly toolbar | fixed | Insert, New sub-assembly, Open, Dissolve, Export assembly, [-Joint;-]{+Joint, Links;+} later also Position,[- Links,-] Motion, Explode, Interference, Print BOM
@ E3 edit
~ Joints list | joints and links | Under the tree while there are joints, "Joints of the assembly": type mark, the two part names and limits; "added automatically" on joints made for touching parts, "not needed" on one that others make up for, "cannot be held" on one that does not fit any longer; {+links stand under them with their kind and ratio, "incomplete" on one that has lost a joint; +}double-click changes one, Delete takes it away

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-Placing, grouping, moving, the joints and Make it move are built; positioning, links, motion, exploded view, interference, parts list and filters come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
+Placing, grouping, moving, the joints, their links and Make it move are built; positioning, motion studies, exploded view, interference, parts list and filters come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
```
