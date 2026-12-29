---
id: R-VIEW-007.CR-2
target: R-VIEW-007
kind: correction
version: pending
date: 2026-12-28
issue: "#107"
summary: "as built (#107): bodies without edges, clicks round again, double-click, the View menu, and what the modes apply to"
from: 3fbe86496688
to: 8265dd7f41c8
---

## Clauses

@ C2 edit
~ A-REND-1 MUST draw in x-ray all faces at 30 % opacity with all edges visible, and in wireframe all edges and no [-faces.-]{+faces; a body that has no edges, such as a ball, MUST be drawn in wireframe as in x-ray.+}
@ C3 edit
~ A-UI-1 MUST let items behind others be highlighted and selected in x-ray and wireframe, and cycle through items under the pointer with repeated [-clicks.-]{+clicks at the same place, from the front to the back and round again; a double-click MUST mean the body that its first click took.+}
@ C4 edit
~ A-UI-1 MUST show the current mode in the picture and the tooltip of its button and checked in its menu, and keep the mode per workspace while the project is [-open.-]{+open; the View menu MUST offer the same choice.+}
@ C6 insert after C5
+ A-REND-1 MUST apply the mode to every body of the 3D view: parts, placed parts, folded sub-assemblies, the exploded view, the variants and a circuit board with its parts; the grid, sketches, reference pictures, marks and labels, the flat pages and the pictures of the history look the same in every mode.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The model can be shown shaded, shaded with edges (the default, assumed), as a wireframe or as an x-ray. X-ray draws all faces at 30 % opacity (assumed) with every edge visible; wireframe draws only edges. In both, hidden items can be picked, and clicking again at the same place moves on to the next item behind. The current mode is always named. Each workspace keeps its own mode while the project is open. Modes never change the model, the selection or an export.
+
+A face with a colour of its own has the colour of its body in x-ray. A section cuts in every mode. The bottom view leaves out its ghost edges in x-ray and wireframe, which show every edge anyway. A tool that asks for a face or an edge takes the first one under the pointer in x-ray and wireframe too; only selecting goes on to what is behind.
 
```
