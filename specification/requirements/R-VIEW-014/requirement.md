---
id: R-VIEW-014
title: Axis widget and free rotation
status: active
version: 0.9.0
rev: 2
page: REQ.VIEW
slot: reqs
order: 14
source: [F-VIEW-1.AC5, F-VIEW-1.AC8, F-VIEW-1.C5, SRC-34]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-06.E1, SCR-SHELL-06.E7, SCR-SHELL-06.E8, SCR-SHELL-06.S4, SCR-SHELL-06.S5, SCR-SHELL-06.I10, SCR-SHELL-06.I11, SCR-SHELL-06.I12, SCR-SHELL-06.A3]
requires: [R-VIEW-002, R-TYPE-009]
hash: 584851bdc4d1
refs: [A-REND-1, A-UI-1, R-TYPE-009, R-VIEW-002, R-VIEW-004, R-VIEW-015]
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show in the viewport's upper-right corner either the view cube or the axis widget, by the member's setting, the view cube when none is stored.
C2: A-UI-1 MUST show a switch button in the icon row of R-VIEW-015, named "Show axes" or "Show view cube", that swaps the two and stores the choice in the member's profile at once (R-TYPE-009).
C3: A-UI-1 MUST draw the axis widget as a ring about 80 px across with a ball on each axis end, X red, Y green and Z blue, the positive ends larger and lettered, the negative ends smaller and paler, turned with the camera including any tilt, the nearer balls drawn over the farther ones.
C4: A-REND-1 MUST let the camera take any orientation, including a horizon tilted about the view direction and the model turned upside down.
C5: A-UI-1 MUST turn the camera freely while the widget is dragged, as a trackball about the point at the centre of the view: a drag inside it across the ring's full width turns the model by 180°, and a drag along the ring tilts the horizon by the angle gone round. A press on a ball becomes such a drag when the pointer has moved 4 px, and is a click (C6) until then.
C6: A-UI-1 MUST turn to the view from an axis end, upright, when its ball is clicked: X right, −X left, −Y front, Y back, Z top, −Z bottom, the same views as the keys and the cube faces of R-VIEW-002.C5, animated as R-VIEW-002.C7 says.
C7: A-REND-1 MUST, while the view is tilted, turn the model upright again as an animated jump to a view, keeping the view direction, at the start of any orbit that is not a drag on the axis widget, and then go on with that orbit.
C8: A-UI-1 MUST show the bottom-view label and markers of R-VIEW-004 only while the view is upright.
C9: A-UI-1 MUST make each ball a button announced with its view, such as "X: Right view", name the switch button, and put both in the tab order.
V1: A drag on the axis widget cannot turn the model upside down, or a middle-drag after it leaves the horizon tilted.
