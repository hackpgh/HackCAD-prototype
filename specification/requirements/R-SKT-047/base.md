---
id: R-SKT-047
title: A selected sketch is drawn in place in the 3D view
status: active
version: 0.11.0
rev: 0
page: REQ.SKT
slot: reqs
order: 47
source: [F-SKT-1.C7, F-SKT-1.AC7]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-005, R-SKT-006, R-VIEW-003]
design: [SCR-MODEL-01.E7, SCR-MODEL-01.S5, SCR-MODEL-01.I4]
hash: f10852adb213
---

C1: A-UI-1 MUST select a sketch outside sketch mode on a click on its row in the model tree or on its card in the Sketches tab, add a sketch to the selection on Shift+click, and keep it in the one selection of the document.
C2: A-REND-1 MUST draw each selected sketch, while no sketch is open, with its plane as a rectangle along the sketch's own axes, in the plane colour filled at 12 % opacity with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side, or the size of the origin planes about its origin for a sketch with no shapes.
C3: A-REND-1 MUST draw the curves of a selected sketch 2 px wide in the accent colour, and its closed regions filled in the accent colour at 15 % opacity.
C4: A-REND-1 MUST draw at the origin of a selected sketch a red arrow along its X axis, a green arrow along its Y axis and a blue arrow along its normal, each 40 px long on screen, the blue one on the side to which a positive extrude distance goes.
C5: A-REND-1 MUST draw dashed, at 50 % opacity, the parts of the rectangle, curves and arrows of C2 to C4 that a body hides.
C6: A-UI-1 MUST label the rectangle, beside its corner nearest the bottom of the view, with the sketch's name and what it lies on, such as "Sketch 2 · on Top face of Extrude 1" or "Sketch 1 · on Front plane".
C7: A-UI-1 MUST NOT move the camera when a sketch is selected.
C8: A-UI-1 MUST stop drawing a sketch in place when it leaves the selection, on a click on empty space, on Esc, on another selection, or when it is opened.
C9: A-REND-1 MUST draw a sketch that has lost its face where it last lay, and label it with its name and "· lost its face".
V1: A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.
<!-- file: TC-1.md -->
---
id: TC-1
title: Select a sketch from the tree and the Sketches tab
verifies: [C1, C7, C8]
---

Framework: Qt Test.

**Given** a 100 × 60 × 40 mm box with Sketch 2, a 30 mm circle on its 100 × 40 side face, and Sketch 3 on the Top plane, in the Model workspace with nothing selected.

**When** Sketch 2's row in the model tree is clicked, then Sketch 3's card in the Sketches tab is Shift-clicked, then Esc is pressed; then Sketch 2 is clicked and empty space is clicked; then Sketch 2 is clicked and double-clicked.

**Then** the selection holds Sketch 2, then Sketch 2 and Sketch 3, each drawn in place, then nothing; then Sketch 2, then nothing; then Sketch 2 opens and is no longer drawn in place. The camera is the same after each click as before it.
<!-- file: TC-2.md -->
---
id: TC-2
title: The plane around the shapes
verifies: [C2]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-1, whose circle spans 30 mm, and an empty Sketch 4 on the Front plane.

**When** each is selected in turn.

**Then** for Sketch 2 the rectangle lies in the side face's plane along the sketch's axes, 39 × 39 mm (30 mm and 4.5 mm on every side), in the plane colour at 12 % with a 1 px border; for Sketch 4 it has the size of the origin planes and is centred on the sketch's origin.
<!-- file: TC-3.md -->
---
id: TC-3
title: Shapes and arrows
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-1 selected.

**When** the view is drawn, and the sketch is then extruded 10 mm.

**Then** the circle is drawn 2 px wide in the accent colour and its disc filled in it at 15 %; at the sketch's origin a red, a green and a blue arrow are 40 px long on screen along X, Y and the normal; the new body lies on the side of the face the blue arrow points to.
<!-- file: TC-4.md -->
---
id: TC-4
title: What a body hides is dashed
verifies: [C5]
---

Framework: Qt Test.

**Given** Sketch 3 of TC-1 on the Top plane, which passes through the box, selected, seen from the front.

**When** the view is drawn.

**Then** the parts of the rectangle and the curves inside the box are dashed at 50 % opacity, and the parts outside it are solid.
<!-- file: TC-5.md -->
---
id: TC-5
title: The label, also for a lost face
verifies: [C6, C9]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-1, and a Sketch 5 whose face was removed by a later change.

**When** each is selected in turn.

**Then** Sketch 2's label names it and its face as the model tree names that face, such as "Sketch 2 · on Right face of Extrude 1", beside the rectangle's corner nearest the bottom of the view; Sketch 5 is drawn where its face was, labelled "Sketch 5 · lost its face".
<!-- file: prose.md -->
**Requirement.** A finished sketch can be selected in the model tree or the Sketches tab, and the 3D view then draws it where it lies: its plane as a light rectangle around its shapes, its shapes in the accent colour with their regions lightly filled, red, green and blue arrows for its X and Y axes and its normal, and a label with its name and what it lies on. The blue arrow points to the side a positive extrude goes. Where a body is in front, those lines are dashed, so a sketch inside or behind the model can still be followed. The camera does not move. A sketch that lost its face is shown where it last was, and says so.

**Rationale.** A sketch has no body, so before this nothing in the view showed where one was, and the member could not tell where an extrude from it would start (SRC-37). The arrows answer "which way is up and which way will it grow"; keeping the camera still keeps the member's own view of the model.

**Notes for the builder.** The selection holds items of bodies only; a sketch has to become an item of the selection, so the tree, the Sketches tab and the view agree (R-VIEW-003 C7).

**Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.

- TC-1 (Qt Test): Select a sketch from the tree and the Sketches tab.
- TC-2 (Qt Test): The plane around the shapes.
- TC-3 (Qt Test): Shapes and arrows.
- TC-4 (Qt Test): What a body hides is dashed.
- TC-5 (Qt Test): The label, also for a lost face.
