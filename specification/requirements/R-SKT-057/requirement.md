---
id: R-SKT-057
title: Only the sketch can be picked while it is open
status: active
version: 0.21.0
rev: 0
page: REQ.SKT
slot: reqs
order: 57
hash: b411a1f28393
source: [F-SKT-1.C10, F-SKT-1.C11, F-SKT-1.AC12, F-SKT-1.AC13, SRC-44]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-015, R-SKT-026, R-SKT-047]
design: [SCR-SKETCH-01.E20, SCR-SKETCH-01.I23]
refs: [A-REND-1, A-UI-1, R-VIEW-012]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST NOT select a face, edge, vertex or body of the model, or a plane, from the 3D view while a sketch is open, by a click, a double-click, a click with Shift or a box drag, except as C3 says.
C2: A-UI-1 MUST treat a click, a double-click and a box drag of C1 as the same action on an empty place of the sketch, so that a click leaves nothing selected and a box drag selects the sketch's shapes: drawn to the right, those that lie in the box as a whole, drawn to the left, also those that it crosses, and with none in it the selection of the sketch is emptied; while a tool of the sketch is on, a box drag selects nothing.
C3: A-UI-1 MUST let the tools that take geometry of the model (Project, From part, Pick a new source and Pick a new face) find under the pointer and pick the edges and faces they can use, let Measure (R-VIEW-012) measure the model without selecting it, and return to C1 when the tool ends.
C4: A-REND-1 MUST NOT draw a face, edge, vertex or body of the model in the hover colour while a sketch is open, except for what a tool of C3, or Measure, would take.
C5: A-UI-1 MUST empty the model's selection when a sketch is opened, so that no command, Delete included, acts on a body, face or edge that was selected before.
C6: A-REND-1 MUST fill the face that the open sketch lies on, with every piece of it that the shown model has, in the plane colour at 12 % opacity with a 1 px border along its edges, cut where a section view cuts the body, as the face is before the selected step while the model is shown so, over the body and under the grid, the axes, the regions and the shapes of the sketch, and leave it out of picking.
C7: A-REND-1 MUST draw no tint of C6 for a sketch on an origin plane, a datum plane or a tangent plane, for one that lost its face, and while the bodies are hidden, and MUST take it away when the sketch is closed.
C8: A-REND-1 MUST draw the sketch's shapes, regions, references and marks over the tint in the same colours as without it, and keep the lines of the grid visible on the tint in every look.
V1: A sketch is open on a face of a part with a second part beside it; every kind of click on both parts is tried with no tool, with a drawing tool and with Project on, and the selection, the hover and the layers of the view are read.
