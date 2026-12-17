---
id: R-VIEW-002
title: Move the camera
status: active
version: 0.9.0
rev: 5
page: REQ.VIEW
slot: reqs
order: 2
source: [F-VIEW-1.AC1, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.C1, F-VIEW-1.C2, F-VIEW-1.C6, F-VIEW-1.C7, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-34]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4, SCR-SHELL-06.I8, SCR-SHELL-06.I9, DLG-SHELL-03.E2]
requires: [R-VIEW-001]
hash: bb670b37a833
refs: [A-REND-1, A-UI-1, R-VIEW-003, R-VIEW-015]
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST orbit with the middle button, pan with Shift and the middle button, and zoom with the wheel, keeping the point under the pointer in place.
C2: A-UI-1 MUST offer "Fusion style" as a setting: the middle button pans, and Shift with it orbits.
C3: A-UI-1 MUST, on a trackpad and in both styles, zoom at the pointer with a two-finger drag and no modifier, orbit with Option (Alt on Windows and Linux) and a two-finger drag, pan with Control and a two-finger drag, and zoom at the pointer with a pinch.
C4: A-REND-1 MUST orbit around the point under the pointer, where beside the model an edge or corner within the 6 px reach of R-VIEW-003 counts with its depth, or the centre of the model when nothing is there, and keep the model's up direction vertical.
C5: A-UI-1 MUST turn to front, top, right, isometric, back, bottom and left with the keys 1 to 7 in this order, and with a click on the matching face or a corner of the view cube.
C6: A-UI-1 MUST switch between perspective and orthographic with O and the projection button of R-VIEW-015, keeping the direction and the size of the model on screen at the orbit point.
C7: A-REND-1 MUST animate a jump to a view for at most 300 ms.
C8: A-UI-1 MUST frame the selection, or the whole model when nothing is selected, with "Zoom to fit".
C9: A-UI-1 MUST keep the whole model framed while it changes and the window is resized, until the member moves the camera for the first time in that project.
C10: A-UI-1 MUST, with a mouse wheel and in both styles, turn the view about the vertical by 15° per notch while Option (Alt) is held and move it by a tenth of the viewport's height per notch while Control is held, taking the turn from whichever axis of the wheel moved and the move along the axis that moved, each in the direction that the same two-finger drag has.
C11: A-UI-1 MUST read Option as Qt::AltModifier and the Control key as Qt::MetaModifier on macOS, and Alt as Qt::AltModifier and Ctrl as Qt::ControlModifier on Windows and Linux.
C12: A-UI-1 MUST treat a left drag with Option (Alt) held as a middle-button drag, Shift included, in both styles, and a left click with Option (Alt) held that moves less than the drag distance as a plain left click.
C13: A-UI-1 MUST list on the Navigation page of Settings what scrolling with no modifier, with Option (Alt) and with Control, a pinch and an Option (Alt) left drag do, and on macOS the line about macOS Zoom taking Control with scrolling first.
C14: A-UI-1 MUST keep what a two-finger drag does, chosen by the keys held when it begins, until its momentum has run out, whatever keys are pressed or released meanwhile.
C15: A-UI-1 MUST keep the keyboard in the 3D view when Alt is released after scrolling with it, instead of passing it to the menu bar.
V1: After each standard view the camera direction equals the named axis within 0.01°.
