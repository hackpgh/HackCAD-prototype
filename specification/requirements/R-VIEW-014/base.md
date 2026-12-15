---
id: R-VIEW-014
title: Axis widget and free rotation
status: active
version: 0.7.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 14
source: [F-VIEW-1.AC5, F-VIEW-1.AC8, F-VIEW-1.C5, SRC-34]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-06.E1, SCR-SHELL-06.E7, SCR-SHELL-06.E8, SCR-SHELL-06.S4, SCR-SHELL-06.S5, SCR-SHELL-06.I10, SCR-SHELL-06.I11, SCR-SHELL-06.I12, SCR-SHELL-06.A3]
requires: [R-VIEW-002, R-TYPE-009]
hash: 5bc4be0c578a
---

C1: A-UI-1 MUST show in the viewport's upper-right corner either the view cube or the axis widget, by the member's setting, the view cube when none is stored.
C2: A-UI-1 MUST show a switch button under the corner widget, "Show axes" or "Show view cube", that swaps the two and stores the choice in the member's profile at once (R-TYPE-009).
C3: A-UI-1 MUST draw the axis widget as a ring about 80 px across with a ball on each axis end, X red, Y green and Z blue, the positive ends larger and lettered, the negative ends smaller and paler, turned with the camera including any tilt, the nearer balls drawn over the farther ones.
C4: A-REND-1 MUST let the camera take any orientation, including a horizon tilted about the view direction and the model turned upside down.
C5: A-UI-1 MUST turn the camera freely while the ring, or the inside of the widget away from a ball, is dragged, as a trackball about the point at the centre of the view, a drag across the widget's full width turning the model by 180°.
C6: A-UI-1 MUST turn to the view from an axis end, upright, when its ball is clicked: X right, −X left, −Y front, Y back, Z top, −Z bottom, the same views as the keys and the cube faces of R-VIEW-002.C5, animated as R-VIEW-002.C7 says.
C7: A-REND-1 MUST, while the view is tilted, turn the model upright again as an animated jump to a view, keeping the view direction, at the start of any orbit that is not a drag on the axis widget, and then go on with that orbit.
C8: A-UI-1 MUST show the bottom-view label and markers of R-VIEW-004 only while the view is upright.
C9: A-UI-1 MUST make each ball a button announced with its view, such as "X: Right view", name the switch button, and put both in the tab order.
V1: A drag on the axis widget cannot turn the model upside down, or a middle-drag after it leaves the horizon tilted.
<!-- file: TC-1.md -->
---
id: TC-1
title: Cube or axes, by the member
verifies: [C1, C2, C3, C9]
---

Qt Test, shell.

**Given** a member with no stored setting and a project with the box.
**When** the corner is looked at; "Show axes" is clicked; the project is closed and another opened; the axis widget is drawn from the isometric view and from the front view.
**Then** the cube shows first; after the click the axis widget shows in its place and the button reads "Show view cube"; the member's profile holds the choice at once and the other project shows the axes; from the front view the Z ball is straight above the centre, the X ball to the right, and the Y ball hidden behind or drawn under the centre, with the colours and sizes of C3; and the six balls and the switch button are reached by Tab with names such as "X: Right view".
<!-- file: TC-2.md -->
---
id: TC-2
title: Free rotation and back upright
verifies: [C4, C5, C7, C8]
---

Qt Test, shell.

**Given** the box in front view with the axis widget showing.
**When** the inside of the widget is dragged straight up across its full width; then the ring is dragged a quarter of the way round; then the middle button is dragged by 1 px; then the view goes to bottom with key 6 and the widget is dragged slightly.
**Then** the first drag turns the model by 180° ± 1°, so that its top faces the bottom of the screen; the ring drag tilts the horizon; the middle-drag first turns the model upright within 300 ms, keeping the view direction within 0.5°, with vertical edges vertical afterwards; and the bottom label shows in the bottom view and goes as soon as the drag tilts it.
<!-- file: TC-3.md -->
---
id: TC-3
title: Balls turn to the axis views
verifies: [C6]
---

Qt Test, shell.

**Given** the box in a tilted view after a drag on the axis widget.
**When** each of the six balls is clicked in turn with time to settle.
**Then** the view direction is along the matching axis within 0.01°, upright, the same as keys 3, 7, 1, 5, 2 and 6 give, and each move ends within 300 ms.
<!-- file: prose.md -->
**Requirement.** The corner shows the view cube or the axis widget, one at a time, by the member's choice; a small button under it swaps them, and the choice follows the member to every project. The axis widget is a ring with coloured balls, X red, Y green and Z blue, larger and lettered on the positive ends. Dragging it turns the model freely like a ball in the hand: the horizon may tilt and the model may turn over. A click on a ball goes to that side's standard view, upright. Any other orbit first turns the model upright again and then orbits as usual, so only the widget ever tilts the view.

Upright means the model's up direction, +Z, points up on the screen; a view straight down or up keeps its own turn about the view direction from the standard views. The camera, which today holds only an azimuth and an elevation, needs a full orientation for C4.

**Rationale.** The developer asked for free rotation with a Blender-style widget for complex parts (SRC-34), and decided that it is the only way to tilt the view, so members cannot get lost upside down by accident.

**Verification.** Qt Test with simulated input, reading the camera and the member's settings.
