---
id: R-SKT-057
title: Only the sketch can be picked while it is open
status: draft
version: pending
rev: 0
page: REQ.SKT
slot: reqs
order: 57
hash: 32ab710b4af3
source: [F-SKT-1.C10, F-SKT-1.C11, F-SKT-1.AC12, F-SKT-1.AC13, SRC-44]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-015, R-SKT-026, R-SKT-047]
design: [SCR-SKETCH-01.E20, SCR-SKETCH-01.I23]
---

C1: A-UI-1 MUST NOT select a face, edge, vertex or body of the model, or a plane, from the 3D view while a sketch is open, by a click, a double-click, a click with Shift or a box drag, except as C3 says.
C2: A-UI-1 MUST treat a click, a double-click and a box drag of C1 as the same action on an empty place of the sketch, so that a click leaves nothing selected and a box drag selects the sketch's shapes in the box.
C3: A-UI-1 MUST let the tools that take geometry of the model (Project, From part, Pick a new source and Pick a new face) find under the pointer and pick the edges and faces they can use, and return to C1 when the tool ends.
C4: A-REND-1 MUST NOT draw a face, edge, vertex or body of the model in the hover colour while a sketch is open, except for what a tool of C3 would take.
C5: A-UI-1 MUST empty the model's selection when a sketch is opened, so that no command, Delete included, acts on a body, face or edge that was selected before.
C6: A-REND-1 MUST fill the face that the open sketch lies on, with every piece of it that the shown model has, in the plane colour at 12 % opacity with a 1 px border along its edges, over the body and under the grid, the axes, the regions and the shapes of the sketch, and leave it out of picking.
C7: A-REND-1 MUST draw no tint of C6 for a sketch on an origin plane, a datum plane or a tangent plane, for one that lost its face, and while the bodies are hidden, and MUST take it away when the sketch is closed.
C8: A-REND-1 MUST draw the sketch's shapes, regions, references and marks over the tint in the same colours as without it.
V1: A sketch is open on a face of a part with a second part beside it; every kind of click on both parts is tried with no tool, with a drawing tool and with Project on, and the selection, the hover and the layers of the view are read.
<!-- file: TC-1.md -->
---
id: TC-1
title: Clicks on the model select nothing
verifies: [C1, C2, C4, C5]
---

Framework: Qt Test.

**Given** two boxes, a face of the first selected, and a sketch with a rectangle opened on that face, no tool on.

**When** the pointer rests on, and then clicks, double-clicks and Shift+clicks the sketch's face, a face, an edge and a corner of the second box; a box is dragged round the rectangle and the second box; Delete is pressed after a click on each.

**Then** the model's selection is empty from the opening of the sketch on; nothing of the model is drawn in the hover colour; the click clears the selection of the sketch; the box drag selects the four lines of the rectangle and nothing else; Delete after a click removes nothing; both boxes are as they were.
<!-- file: TC-2.md -->
---
id: TC-2
title: The reference tools still pick
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the sketch of TC-1.

**When** Project is switched on, an edge and a face of the second box are hovered and clicked, and Esc ends the tool; then the same edge is clicked; the same is done with Pick a new source for a projected edge that lost its source.

**Then** with the tool on the edge and the face light up and their edges are projected; after Esc nothing lights up and the click selects nothing; Pick a new source takes the clicked edge, and then the model cannot be picked either.
<!-- file: TC-3.md -->
---
id: TC-3
title: The tint of the sketch's face
verifies: [C6, C7, C8]
---

Framework: Qt Test.

**Given** a sketch with a closed rectangle, a reference and a line in conflict on the top face of a box, in the light, dark and high contrast looks.

**When** the layers of the view are read while the sketch is open, with the bodies hidden and shown again, after it is finished, and for the same sketch on the Top plane, and for one that lost its face.

**Then** while it is open on the face, the face is filled in the plane colour at 12 % with a 1 px border and lies under the grid, the axes, the regions and the shapes; the colours of the shapes, the region, the reference and the conflict equal those on the Top plane; there is no tint in the other cases, nor after Finish sketch.
<!-- file: prose.md -->
**Requirement.** While a sketch is open, the model behind it cannot be picked: its faces, edges and bodies do not light up and are not selected, and a click on them is a click on the empty canvas. The tools that take edges or faces of the model as references are the exception, for as long as they are on. The face the sketch lies on is tinted in the colour that planes have.

**Rationale.** With no tool on, a click beside the sketch's shapes went through to the model and selected the face behind it, although no sketch command works on a face; what happened next was undefined (SRC-44). The tint uses the plane colour at the strength it has for a selected sketch's plane, because no shape, region, reference or conflict of a sketch uses that colour.

**Verification.** Clicks, hover and layers are read from the view.

- TC-1 (Qt Test): Clicks on the model select nothing.
- TC-2 (Qt Test): The reference tools still pick.
- TC-3 (Qt Test): The tint of the sketch's face.
