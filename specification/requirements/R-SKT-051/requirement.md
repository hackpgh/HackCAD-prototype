---
id: R-SKT-051
title: Sketch on an origin plane without selecting one first
status: active
version: 0.13.0
rev: 0
page: REQ.SKT
slot: reqs
order: 51
source: [F-SKT-1.C1, F-SKT-1.AC9, SRC-38]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-005, R-SKT-015]
design: [SCR-SKETCH-01.E15, SCR-SKETCH-01.I1, SCR-SKETCH-01.I9]
hash: 4262a35a8194
pins: [specification@0.17.2]
---

C1: A-UI-1 MUST let the Sketch tool start whatever is selected, and drop a selection it cannot use (a body, an edge, a vertex, a sketch, or more than one face) when it starts, then wait for a face or plane as with nothing selected.
C2: A-UI-1 MUST show in the hint bar, while the Sketch tool waits for a face or plane, the buttons "Top (XY)", "Front (XZ)" and "Right (YZ)", with the tooltips "Sketch on the Top plane (XY)", "Sketch on the Front plane (XZ)" and "Sketch on the Right plane (YZ)".
C3: A-UI-1 MUST light the plane of a button of C2 in the view while the button is hovered or has the focus, as a plane under the pointer is lit.
C4: A-UI-1 MUST start the sketch on the plane of a button of C2 when it is clicked, or Enter is pressed on it, as a click on that plane in the view does.
C5: A-REND-1 MUST draw the three origin planes, while the Sketch tool waits, as squares about the origin reaching 10 % of the bodies' largest extent beyond the bodies of the project on every side, and at least 100 mm across.
C6: A-UI-1 MUST take a click on an origin plane where the plane is under the pointer and no body face is, at the size of C5.
V1: With a body selected in a project whose boards cover the origin, Sketch starts, offers the three planes in the hint bar, lights each on hover and starts a sketch on the one clicked.
