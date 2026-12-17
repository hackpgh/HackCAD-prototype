**Requirement.** A finished sketch can be selected in the model tree or the Sketches tab, and the 3D view then draws it where it lies: its plane as a light rectangle around its shapes, its shapes in the accent colour with their regions lightly filled, red, green and blue arrows for its X and Y axes and its normal, and a label with its name and what it lies on. The blue arrow points to the side a positive extrude goes. Where a body is in front, those lines are dashed, so a sketch inside or behind the model can still be followed. The camera does not move. A sketch that lost its face is shown where it last was, and says so.

**Rationale.** A sketch has no body, so before this nothing in the view showed where one was, and the member could not tell where an extrude from it would start (SRC-37). The arrows answer "which way is up and which way will it grow"; keeping the camera still keeps the member's own view of the model.

**Notes for the builder.** The selection holds items of bodies only; a sketch has to become an item of the selection, so the tree, the Sketches tab and the view agree (R-VIEW-003 C7).

**Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.

- TC-1 (Qt Test): Select a sketch from the tree and the Sketches tab.
- TC-2 (Qt Test): The plane around the shapes.
- TC-3 (Qt Test): Shapes and arrows.
- TC-4 (Qt Test): What a body hides is dashed.
- TC-5 (Qt Test): The label, also for a lost face.
