---
id: R-VIEW-002
title: Move the camera
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 2
source: [F-VIEW-1.AC1, F-VIEW-1.C1, F-VIEW-1.C2, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4]
requires: [R-VIEW-001]
hash: c01f3d3c0372
---

C1: A-UI-1 MUST orbit with the middle button, pan with Shift and the middle button, and zoom with the wheel, keeping the point under the pointer in place.
C2: A-UI-1 MUST offer "Fusion style" as a setting: the middle button pans, and Shift with it orbits.
C3: A-UI-1 MUST orbit with a two-finger drag, pan with Shift and a two-finger drag, and zoom with a pinch on a trackpad.
C4: A-REND-1 MUST orbit around the point under the pointer, or the centre of the model when nothing is there, and keep the model's up direction vertical.
C5: A-UI-1 MUST turn to front, top, right, isometric, back, bottom and left with the keys 1 to 7 in this order, and with a click on the matching face or a corner of the view cube.
C6: A-UI-1 MUST switch between perspective and orthographic with O and the button, keeping the direction and the size of the model on screen at the orbit point.
C7: A-REND-1 MUST animate a jump to a view for at most 300 ms.
C8: A-UI-1 MUST frame the selection, or the whole model when nothing is selected, with "Zoom to fit".
V1: After each standard view the camera direction equals the named axis within 0.01°.
<!-- file: TC-1.md -->
---
id: TC-1
title: Standard views
verifies: [C5, C7]
---

Qt Test, shell.

**Given** a box in an arbitrary view.
**When** 1 to 7 are pressed in turn with time to settle, and then each face of the cube is clicked.
**Then** the view direction is along −/+ the matching axis within 0.01°, and along (−1, 1, −1) normalised for isometric, looking from front-right-top; each move ends within 300 ms; and keys and cube agree.
<!-- file: TC-2.md -->
---
id: TC-2
title: Orbit, pan, zoom in both styles
verifies: [C1, C2, C3, C4]
---

Qt Test, shell.

**Given** a 100 mm box with one corner under the pointer.
**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then the trackpad gestures are sent.
**Then** in the default style the first turns the view with the corner fixed on screen within 1 px and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; and the gestures do the same as their mouse equivalents.
<!-- file: TC-3.md -->
---
id: TC-3
title: Projection and fit
verifies: [C6, C8]
---

Qt Test, shell.

**Given** the box in perspective.
**When** O is pressed twice; then one of two bodies is selected and "Zoom to fit" is run; then nothing is selected and it is run again.
**Then** the edge through the orbit point keeps its length on screen within 2 %; the selected body fills 70 to 95 % of the viewport's smaller side; and then both bodies do.
<!-- file: prose.md -->
**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. On a trackpad, two fingers orbit, Shift and two fingers pan, and a pinch zooms. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model.

Assumed: SketchUp style as the default (the UX design leaves this open, SRC-16#p35); the order of keys 5 to 7; the trackpad gestures; and the 0.3 seconds. Support for a 3D mouse is also an open question and is not included.

**Rationale.** Members arrive from both SketchUp and Fusion, and navigation is the first thing that feels wrong.

**Verification.** Qt Test with simulated input, reading the camera.
