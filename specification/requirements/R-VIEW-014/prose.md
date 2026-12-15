**Requirement.** The corner shows the view cube or the axis widget, one at a time, by the member's choice; a small button under it swaps them, and the choice follows the member to every project. The axis widget is a ring with coloured balls, X red, Y green and Z blue, larger and lettered on the positive ends. Dragging it turns the model freely like a ball in the hand: the horizon may tilt and the model may turn over. A click on a ball goes to that side's standard view, upright. Any other orbit first turns the model upright again and then orbits as usual, so only the widget ever tilts the view.

Upright means the model's up direction, +Z, points up on the screen; a view straight down or up keeps its own turn about the view direction from the standard views. The camera, which today holds only an azimuth and an elevation, needs a full orientation for C4.

**Rationale.** The developer asked for free rotation with a Blender-style widget for complex parts (SRC-34), and decided that it is the only way to tilt the view, so members cannot get lost upside down by accident.

**Verification.** Qt Test with simulated input, reading the camera and the member's settings.
