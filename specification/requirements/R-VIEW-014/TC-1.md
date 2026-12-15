---
id: TC-1
title: Cube or axes, by the member
verifies: [C1, C2, C3, C9]
---

Qt Test, shell.

**Given** a member with no stored setting and a project with the box.
**When** the corner is looked at; "Show axes" is clicked; the project is closed and another opened; the axis widget is drawn from the isometric view and from the front view.
**Then** the cube shows first; after the click the axis widget shows in its place and the button is named "Show view cube"; the member's profile holds the choice at once and the other project shows the axes; from the front view the Z ball is straight above the centre, the X ball to the right, and the Y ball hidden behind or drawn under the centre, with the colours and sizes of C3; and the six balls and the switch button are reached by Tab with names such as "X: Right view".
