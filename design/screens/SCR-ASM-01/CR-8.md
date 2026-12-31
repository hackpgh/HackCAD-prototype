---
id: SCR-ASM-01.CR-8
target: SCR-ASM-01
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): Position is in the toolbar, the status block counts placed, partly placed and free parts, and a drag keeps to positioning constraints"
pins: [definition@0.12.4]
from: 17d8afe80fe3
to: 2bbd7704d944
---

## Clauses

@ E1 edit
~ Assembly toolbar | fixed | Insert, New sub-assembly, Open, Dissolve, Export assembly, Joint, {+Position, +}Links, Explode, Interference, Print BOM; later also [-Position, -]Motion
@ E8 edit
~ Placement count | part constraints | In the status block: "6 placed · 2 [-free".-]{+free",+} [-Not-]{+with+} [-built-]{+"1+} [-yet-]{+partly+} [-(#105)-]{+placed" between them while there is one; what there is none of is left out. How the parts are marked is on SCR-ASM-04+}
@ I2 edit
~ Dragging a part moves it only as its joints{+ and positioning constraints+} allow; a part held by a fixed joint moves the whole fixed group

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -37,3 +37,3 @@
           VStack(alignment: .leading, spacing: 3) {
-            Text("6 placed · 2 free").bold().id("E8")
+            Text("6 placed · 1 partly placed · 2 free").bold().id("E8")
             Text("Simplified: Gantry").foregroundStyle(.secondary)
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-Placing, grouping, moving, the joints, their links, Make it move, the exploded view, the check for interference, the bill of materials and the filters are built; positioning and motion studies come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
+Placing, grouping, moving, positioning, the joints, their links, Make it move, the exploded view, the check for interference, the bill of materials and the filters are built; motion studies come with their own issue. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
```
