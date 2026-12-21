**Requirement.** While a sketch is open the axes stay in the view. The sketch's own x and y run through its origin across the whole view; where the X, Y or Z line of the project's origin lies in the sketch's plane it is drawn too, in its own colour: X red, Y green, Z blue. On the Top plane the sketch's axes are the X and Y lines, on the Front plane X and Z, on the Right plane Y and Z. A line that crosses the plane is only the origin mark. The grey reference planes, the rectangle of a selected sketch and the ground grid stay out of an open sketch, also in a project without bodies. Only while the member picks a new place for the open sketch do the planes come back, because they can be clicked.

**Rationale.** An earlier request hid the grey reference planes while sketching (SRC-43); the axes went with them, because only the ground grid of R-VIEW-016, which is for the 3D view without a sketch, drew the X and Y lines, and the sketch drew nothing but a small cross. The axes are what tells a maker where zero is, so they stay.

**Verification.** The layers of the view are read on each plane and on a face, with the bodies shown and hidden.

- TC-1 (Qt Test): The Top, Front and Right planes.
- TC-2 (Qt Test): A sketch on a face.
- TC-3 (Qt Test): No plane, bodies shown and hidden, 200 %.
