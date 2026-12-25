---
id: R-SKT-057.CR-1
target: R-SKT-057
kind: correction
version: pending
date: 2026-12-25
issue: "#337"
summary: "as built (#337): a box drawn to the right takes whole shapes and one to the left also crossed ones, Measure still reads the model, the tint is cut by a section view, and the grid stays visible on it"
from: 5f63cfc470bd
to: 9f20361ef4f0
---

## Clauses

@ C2 edit
~ A-UI-1 MUST treat a click, a double-click and a box drag of C1 as the same action on an empty place of the sketch, so that a click leaves nothing selected and a box drag selects the sketch's [-shapes-]{+shapes: drawn to the right, those that lie+} in the [-box.-]{+box as a whole, drawn to the left, also those that it crosses, and with none in it the selection of the sketch is emptied; while a tool of the sketch is on, a box drag selects nothing.+}
@ C3 edit
~ A-UI-1 MUST let the tools that take geometry of the model (Project, From part, Pick a new source and Pick a new face) find under the pointer and pick the edges and faces they can use, {+let Measure (R-VIEW-012) measure the model without selecting it, +}and return to C1 when the tool ends.
@ C4 edit
~ A-REND-1 MUST NOT draw a face, edge, vertex or body of the model in the hover colour while a sketch is open, except for what a tool of [-C3-]{+C3, or Measure,+} would take.
@ C6 edit
~ A-REND-1 MUST fill the face that the open sketch lies on, with every piece of it that the shown model has, in the plane colour at 12 % opacity with a 1 px border along its edges, {+cut where a section view cuts the body, as the face is before the selected step while the model is shown so, +}over the body and under the grid, the axes, the regions and the shapes of the sketch, and leave it out of picking.
@ C8 edit
~ A-REND-1 MUST draw the sketch's shapes, regions, references and marks over the tint in the same colours as without [-it.-]{+it, and keep the lines of the grid visible on the tint in every look.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** While a sketch is open, the model behind it cannot be picked: its faces, edges and bodies do not light up and are not selected, and a click on them is a click on the empty canvas. The tools that take edges or faces of the model as references are the exception, for as long as they are on. The face the sketch lies on is tinted in the colour that planes have.
+**Requirement.** While a sketch is open, the model behind it cannot be picked: its faces, edges and bodies do not light up and are not selected, and a click on them is a click on the empty canvas. The tools that take edges or faces of the model as references are the exception, for as long as they are on; so is Measure, which reads the model and selects nothing. The face the sketch lies on is tinted in the colour that planes have.
 
```
