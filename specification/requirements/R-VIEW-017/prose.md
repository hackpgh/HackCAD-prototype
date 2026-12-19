**Requirement.** When the member chooses a step, the 3D view brings what that step drew or changed to its middle (SRC-42): a sketch's curves, the faces a feature made or changed, or the part when the step has nothing of its own to show. It keeps the direction the member looks from, never comes closer by itself, moves back only when the area does not fit with a margin, and holds still when the area is already near the middle. The move is the short eased turn of the standard views, and instant when the system asks for less motion. Choosing a step also ends the framing of the whole model that a new project starts with (R-VIEW-002 C9).

**Rationale.** Before, choosing a step changed the shape under a camera that stayed where it was, or, in a view the member had never moved, refitted the whole model at once, zooming in and out: either way the result was unpredictable, and a step could land at the edge of the view. The thresholds are recommended defaults: 15 % of the width and height around the middle counts as "near the middle", so small steps do not make the view twitch; the margin of 7.5 % of the smaller side is the room Zoom to fit already leaves (it fills 85 %). Not zooming in keeps the member's sense of scale; a member who wants the step to fill the view has Zoom to fit.

**Notes for the builder.** Today nothing moves the camera when a step is chosen: `Timeline::choose` selects the step's body and rolls back, `ModelTree::select` only selects, and `Viewport::bodiesChanged` refits the whole model only while `m_untouched`. The changed faces of each step are in the view `step_shapes` (`StepShape::Body::changed`), which `StepPictures` already reads with meshes; a sketch's drawing is what the step pictures draw for a sketch (R-HIST-011 C9). `Camera::fit` gives the zoom of C6 when its result is farther back than the current camera; `CameraTurn::goTo` gives the eased turn and the reduced-motion cut of C7. The rectangle of C4 is that of the projected points; in perspective its centre is brought to the middle at the depth of the area's centre.

**Verification.** A part of four steps is stepped through in the history bar and the model tree after the view was turned and zoomed; the camera is read after each move.

- TC-1 (Qt Test): Stepping between steps 3 and 4 centres each.
- TC-2 (Qt Test): A step near the middle does not move the view.
- TC-3 (Qt Test): Back out for a large step, never in for a small one.
- TC-4 (Qt Test): What counts as a step's area.
- TC-5 (Qt Test): Less motion, the member's own move, hover and the Split view.
