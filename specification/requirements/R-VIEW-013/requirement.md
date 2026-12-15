---
id: R-VIEW-013
title: Pan and Orbit buttons
status: active
version: 0.8.5
rev: 1
page: REQ.VIEW
slot: reqs
order: 13
source: [F-VIEW-1.AC7, F-VIEW-1.C7, SRC-34]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-06.E9, SCR-SHELL-06.E10, SCR-SHELL-06.S6, SCR-SHELL-06.I13]
requires: [R-VIEW-002]
hash: 8fc4c3bd5553
refs: [A-UI-1, R-VIEW-002]
---

C1: A-UI-1 MUST show checkable "Pan" and "Orbit" buttons side by side in the viewport's upper-right column, below the corner widget and its switch when there is one and above the projection button, with at most one of them on.
C2: A-UI-1 MUST pan with a left drag while "Pan" is on, keeping the point under the pointer under it, as the pan of R-VIEW-002.C1 does.
C3: A-UI-1 MUST orbit with a left drag while "Orbit" is on, about the same point and keeping the model upright, as the orbit of R-VIEW-002.C1 does.
C4: A-UI-1 MUST NOT select, add to the selection, box-select or highlight on hover with the left button while either button is on.
C5: A-UI-1 MUST show an open hand over the viewport while "Pan" is on, a closed hand while panning, and turning arrows while "Orbit" is on.
C6: A-UI-1 MUST show "Drag to pan · Esc to stop" or "Drag to orbit · Esc to stop" in the hint bar while the matching button is on, with guided mode off too.
C7: A-UI-1 MUST end the mode when its button is clicked again, when Esc is pressed, when a tool starts, when the workspace changes or when another project opens; that Esc MUST NOT clear the selection.
C8: A-UI-1 MUST keep the middle button, the wheel, the trackpad gestures and the left drag with Option (Alt) of R-VIEW-002 working while either button is on.
C9: A-UI-1 MUST name both buttons and announce whether each is on, and put them in the tab order after the corner widget.
V1: A left drag with "Pan" on changes the selection, or a left drag with it off moves the camera.
