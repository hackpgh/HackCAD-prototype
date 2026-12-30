---
id: R-VIEW-018
title: Bring into view on demand, and turn the automatic move off
status: active
version: 0.19.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 18
source: [SRC-42, F-VIEW-1.C13, F-VIEW-1.AC19]
constrained_by: [A-UI-1]
requires: [R-VIEW-017]
design: [SCR-SHELL-06.E14, SCR-SHELL-06.I7, SCR-SHELL-06.I18, DLG-SHELL-03.E7]
hash: 099d06a385e9
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST offer View ▸ "Bring into view", right after "Zoom to fit", with the key Shift+F, which moves the camera as R-VIEW-017 C5 to C7 say, also where R-VIEW-017 C4 would leave it, to the area of interest of the chosen steps (R-VIEW-017 C2, C3) when the selection is one or more steps, else to the points of what is selected, else to the whole model.
C2: A-UI-1 MUST frame with "Zoom to fit" (R-VIEW-002 C8), when the selection is one or more steps, their area of interest of R-VIEW-017 C2 and C3, instead of the whole model.
C3: A-UI-1 MUST offer on the Navigation page of Settings a checkbox "Bring a chosen step into view", checked at first, with the line "When you choose a step, the view moves to it without zooming in. Shift+F does it any time." under it, which turns the move of R-VIEW-017 C1 off and on at once.
C4: A-UI-1 MUST leave the camera where it is when a step is chosen while the checkbox of C3 is unchecked, and still bring into view with C1 and frame with C2.
C5: A-UI-1 MUST store the choice of C3 per member, not in the project, so that it holds in every project they open.
V1: Shift+F, the menu item and Zoom to fit are tried with a step, faces and nothing selected; the checkbox is unchecked, a step chosen, and the setting read back after a restart.
