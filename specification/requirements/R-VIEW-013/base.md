---
id: R-VIEW-013
title: Pan and Orbit buttons
status: active
version: 0.7.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 13
source: [F-VIEW-1.AC7, F-VIEW-1.C7, SRC-34]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-06.E9, SCR-SHELL-06.E10, SCR-SHELL-06.S6, SCR-SHELL-06.I13]
requires: [R-VIEW-002]
hash: 1fad1301d6c7
---

C1: A-UI-1 MUST show checkable "Pan" and "Orbit" buttons side by side in the viewport's upper-right column, below the corner widget and its switch when there is one and above the projection button, with at most one of them on.
C2: A-UI-1 MUST pan with a left drag while "Pan" is on, keeping the point under the pointer under it, as the pan of R-VIEW-002.C1 does.
C3: A-UI-1 MUST orbit with a left drag while "Orbit" is on, about the same point and keeping the model upright, as the orbit of R-VIEW-002.C1 does.
C4: A-UI-1 MUST NOT select, add to the selection, box-select or highlight on hover with the left button while either button is on.
C5: A-UI-1 MUST show an open hand over the viewport while "Pan" is on, a closed hand while panning, and turning arrows while "Orbit" is on.
C6: A-UI-1 MUST show "Drag to pan · Esc to stop" or "Drag to orbit · Esc to stop" in the hint bar while the matching button is on.
C7: A-UI-1 MUST end the mode when its button is clicked again, when Esc is pressed, when a tool starts or when the workspace changes; that Esc MUST NOT clear the selection.
C8: A-UI-1 MUST keep the middle button, the wheel and the trackpad gestures of R-VIEW-002 working while either button is on.
C9: A-UI-1 MUST name both buttons and announce whether each is on, and put them in the tab order after the corner widget.
V1: A left drag with "Pan" on changes the selection, or a left drag with it off moves the camera.
<!-- file: TC-1.md -->
---
id: TC-1
title: Pan and Orbit with the left button
verifies: [C1, C2, C3, C4, C5]
---

Qt Test, shell.

**Given** the 100 mm box with its top face selected, in front view.
**When** "Pan" is clicked and the left button is dragged from a corner by 50 px; then "Orbit" is clicked and the left button is dragged by 50 px; then the left button is clicked on another face.
**Then** "Pan" is checked, the cursor is an open hand, then a closed hand during the drag, and the corner stays under the pointer within 1 px with no turn; clicking "Orbit" unchecks "Pan", the cursor shows turning arrows and the drag turns the view with vertical edges still vertical; the buttons sit under the corner widget and above the projection button; and the top face is still the only selection, with no hover highlight during either mode.
<!-- file: TC-2.md -->
---
id: TC-2
title: Ending the mode and other input
verifies: [C6, C7, C8, C9]
---

Qt Test, shell.

**Given** the box with its top face selected and "Pan" on.
**When** the hint bar is read; the wheel is turned and the middle button dragged; then Esc is pressed; then "Orbit" is turned on and Sketch is started; then "Pan" is turned on and clicked again; then "Pan" is turned on and the workspace changes to Assembly and back.
**Then** the hint bar says "Drag to pan · Esc to stop"; the wheel zooms and the middle button orbits; Esc turns "Pan" off and the top face stays selected; starting Sketch turns "Orbit" off; the second click turns "Pan" off; the change of workspace turns it off; and the accessible names are "Pan" and "Orbit", with the checked state announced, reached by Tab after the corner widget.
<!-- file: prose.md -->
**Requirement.** Two buttons under the corner widget, "Pan" with a hand and "Orbit" with turning arrows, make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool or changing workspace ends it; that Esc keeps the selection. The middle button, the wheel and the trackpad still work as always.

**Rationale.** The developer asked for a pan tool (SRC-34): a visible control any member finds, which needs no middle button and no modifier knowledge, and which never clashes with selection because selection is off while it is on. Option + left drag (R-VIEW-002.C12) is the fast way for those who know it.

**Verification.** Qt Test with simulated input, reading the camera, the selection, the cursor and the hint bar.
