---
id: R-VIEW-002
title: Move the camera
status: active
version: 0.4.3
rev: 1
page: REQ.VIEW
slot: reqs
order: 2
source: [F-VIEW-1.AC1, F-VIEW-1.C1, F-VIEW-1.C2, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4]
requires: [R-VIEW-001]
hash: 53b0a332cdd7
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST orbit with the middle button, pan with Shift and the middle button, and zoom with the wheel, keeping the point under the pointer in place.
C2: A-UI-1 MUST offer "Fusion style" as a setting: the middle button pans, and Shift with it orbits.
C3: A-UI-1 MUST orbit with a two-finger drag, pan with Shift and a two-finger drag, and zoom with a pinch on a trackpad.
C4: A-REND-1 MUST orbit around the point under the pointer, or the centre of the model when nothing is there, and keep the model's up direction vertical.
C5: A-UI-1 MUST turn to front, top, right, isometric, back, bottom and left with the keys 1 to 7 in this order, and with a click on the matching face or a corner of the view cube.
C6: A-UI-1 MUST switch between perspective and orthographic with O and the button, keeping the direction and the size of the model on screen at the orbit point.
C7: A-REND-1 MUST animate a jump to a view for at most 300 ms.
C8: A-UI-1 MUST frame the selection, or the whole model when nothing is selected, with "Zoom to fit".
C9: A-UI-1 MUST keep the whole model framed while it changes and the window is resized, until the member moves the camera for the first time in that project.
V1: After each standard view the camera direction equals the named axis within 0.01°.
