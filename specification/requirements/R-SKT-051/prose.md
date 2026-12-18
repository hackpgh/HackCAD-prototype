**Requirement.** A sketch can always be put on one of the three origin planes, the Top (XY), Front (XZ) and Right (YZ) planes, without selecting anything first (SRC-38). The Sketch tool starts whatever is selected and drops a selection it cannot use. While it waits for a face or plane, the hint bar has a small button for each origin plane: hovering one lights the plane, a click starts the sketch on it. The planes are drawn large enough to reach around the model, so they can also be clicked beside it.

**Rationale.** The developer could not put a sketch on a base plane. Sketch with nothing selected did wait for a click on a plane (SCR-SKETCH-01 I9), but the planes were drawn 100 mm across and a face is taken before a plane, so in a woodworking project the boards covered them; and with a body or a step selected, as after an extrude, the Sketch tool was greyed with "Select a face first". Buttons that name the planes reach them wherever they are, and give newcomers the words XY, XZ and YZ that other CAD programs use.

**Notes for the builder.** The Sketch tool's usable selections are in `tool_words.cpp` (`NOTHING | FACE`); C1 makes it usable with any selection, and `SketchPlacement::begin()` already takes one face. The hint bar buttons belong to `SketchPlacement` beside its hint; their hover uses the same lit plane as `targetAt()`. C5 changes `PLANE`, the half side of 50 mm, into a size from the bodies' bounding box, in the view's origin planes and in `targetAt()` alike.

**Verification.** With a body selected in a project whose boards cover the origin, Sketch starts, offers the three planes in the hint bar, lights each on hover and starts a sketch on the one clicked.

- TC-1 (Qt Test): Sketch starts with a body selected.
- TC-2 (Qt Test): The plane buttons.
- TC-3 (Qt Test): The planes reach around the model.
