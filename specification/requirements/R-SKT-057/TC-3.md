---
id: TC-3
title: The tint of the sketch's face
verifies: [C6, C7, C8]
---

Framework: Qt Test.

**Given** a sketch with a closed rectangle, a reference and a line in conflict on the top face of a box, in the light, dark and high contrast looks.

**When** the layers of the view are read while the sketch is open, with the bodies hidden and shown again, after it is finished, and for the same sketch on the Top plane, and for one that lost its face.

**Then** while it is open on the face, the face is filled in the plane colour at 12 % with a 1 px border and lies under the grid, the axes, the regions and the shapes; the colours of the shapes, the region, the reference and the conflict equal those on the Top plane; there is no tint in the other cases, nor after Finish sketch.
