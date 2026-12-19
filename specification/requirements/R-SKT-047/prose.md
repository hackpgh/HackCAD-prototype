**Requirement.** A finished sketch can be selected in the model tree or the Sketches tab, and the 3D view then draws it where it lies: its plane as a light rectangle around its shapes, its shapes in the accent colour with their regions lightly filled, red, green and blue arrows for its X and Y axes and its normal, and a label with its name and what it lies on. The blue arrow points to the side a positive extrude goes. Where a body is in front, those lines are dashed, so a sketch inside or behind the model can still be followed. The camera does not move. A sketch that lost its face is shown where it last was, and says so.

**Rationale.** A sketch has no body, so before this nothing in the view showed where one was, and the member could not tell where an extrude from it would start (SRC-37). The arrows answer "which way is up and which way will it grow"; keeping the camera still keeps the member's own view of the model.

**Notes for the builder.** The selection holds items of bodies only; a sketch has to become an item of the selection, so the tree, the Sketches tab and the view agree (R-VIEW-003 C7).

**As built (#229).** A sketch in the selection is an item of kind body with the sketch's ID, as the model tree made it already; the view keeps it through a rebuild. The drawing is a layer of the view (`SketchInPlace`), not part of the scene: the plane, the fills, the curves and the three arrows are drawn depth-tested, and the same lines again in dashes at half strength over everything, so where nothing hides them the dashes lie on the solid lines. Each sketch takes 11 of the renderer's 24 layers, so at most two selected sketches are drawn at a time. The face in the label is named in the core's words (`naming::words`), such as "Side 1" or "Top face"; the model tree does not name faces. Sketches still cannot be picked in the view; a click on one fell through to the empty space behind and deselected it, reported as a bug in SRC-38 (#240).

**Picking the drawn sketch (#240).** The drawing answers the pointer like the things of the model: a click on its curves, its filled regions or its label keeps the sketch selected, Shift+click takes it out, a double-click opens it, and hovering draws its curves thicker in the hover colour. The bare plane rectangle takes the pointer only where nothing of a body is under it (a face, or an edge or vertex within 6 px, as the view would pick it), and a body face in front of the sketch is found first, so the model can still be picked around and in front of a selected sketch. Only a click where nothing is, neither a body nor the drawing, is a click on empty space (C8).

**The label in the window (#250).** The renderer draws the label's box and text last, over everything. The view also keeps a label widget at the same place for screen readers; where the renderer draws into the window itself (macOS, Windows, Linux with X11), Qt painted that widget's place as an empty white box over the picture, and as the widget follows the camera a moment late, part of the text showed beside the box while the view turned. The widget now has a window of its own that stays unseen, as the view corner has, and the bottom view's labels likewise.

**A stray click keeps it (#257, SRC-40).** A click on empty space, or on anything that is not a part, used to deselect the sketch and hide it, which the developer found confusing and expected to happen often. A selected sketch now stays until something else is picked, it is Shift-clicked, Esc is pressed or the lists choose otherwise. With no sketch selected, a click on empty space still clears the selection (R-VIEW-003 C4). A box drag follows the same rule (#251): one that encloses or, from right to left, crosses no part of a body keeps the sketch, wherever it lies, within the sketch's drawing or beside it; one that holds parts selects them, as any other pick does, and so does a box from right to left over the label that crosses a face behind it.

**Leaving a sketch (#256).** Finishing a sketch used to leave nothing selected, and the Sketches tab, listed again to drop the "(open)" mark, could select whichever card was current, so the first sketch showed up selected instead of the one just edited. Leaving a sketch by Finish sketch, Esc or another workspace now selects that sketch, so the member sees at once where it lies (C13); a sketch left empty is removed as before. Listing the sketches only remembers the current card and never selects it.

**Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.

- TC-1 (Qt Test): Select a sketch from the tree and the Sketches tab.
- TC-2 (Qt Test): The plane around the shapes.
- TC-3 (Qt Test): Shapes and arrows.
- TC-4 (Qt Test): What a body hides is dashed.
- TC-5 (Qt Test): The label, also for a lost face.
- TC-6 (Qt Test): A click on the drawn sketch keeps it selected.
- TC-7 (Qt Test): The label can be read over the planes, from every side.
- TC-8 (Qt Test): A click where no part is keeps a selected sketch.
- TC-9 (Qt Test): A box that holds no part keeps a selected sketch.
- TC-10 (Qt Test): The sketch just left stays selected.
