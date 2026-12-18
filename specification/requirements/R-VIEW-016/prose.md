**Requirement.** The 3D view shows a light grid on the ground, the Top plane (XY), so that a member can tell the size of what they draw at a glance (SRC-38). The lines are spaced in the project's units, and the spacing grows as the view zooms out so that the lines never crowd; the status bar names the spacing. The lines through the origin are tinted red and green as the X and Y axes are. The grid fades at its edge and when the view looks along the ground, bodies hide it, and it is not drawn while a sketch is open, which has its own. It is on at first and is turned off in the View menu, a choice kept for the member.

**Rationale.** The developer asked for a simple visual reference for the approximate size of a sketch. Newcomer aids are on by default in HackCAD, and controls inside the view stay few and small, so the switch is a menu item and the spacing is told in the status bar rather than written in the view.

**Notes for the builder.** The sketch canvas already draws a grid with `render::grid()` and `render::grid_step()` over the unit steps of `gridSteps()` (sketch_canvas.cpp); the ground grid uses the same, on the Top plane, as a layer of the viewport that is depth-tested and not `over`. The fade of C4 and C5 is the layer's opacity per line or a second, fainter layer at the edge; either meets the clause. The axis colours are those of the axis widget (SCR-SHELL-06.E7).

**Verification.** The grid is read from the view's layers for its plane, colours, step and extent at several zooms in each unit system; the status bar text is compared; the menu choice is read back after a restart.

- TC-1 (Qt Test): The grid lies on the ground, behind bodies.
- TC-2 (Qt Test): The step follows the zoom and the units.
- TC-3 (Qt Test): Looking along the ground, and in a sketch.
- TC-4 (Qt Test): Show grid is kept for the member.
