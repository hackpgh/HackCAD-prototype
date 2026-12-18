---
id: R-SKT-048
title: Bodies can be hidden while a sketch is open
status: active
version: 0.11.0
rev: 0
page: REQ.SKT
slot: reqs
order: 48
source: [F-SKT-1.C8, F-SKT-1.AC8]
constrained_by: [A-EVAL-1, A-REND-1, A-UI-1]
requires: [R-SKT-015]
design: [SCR-SKETCH-01.E13, SCR-SKETCH-01.S10, SCR-SKETCH-01.I19, SCR-SKETCH-01.A4]
hash: 3ab39230195e
---

C1: A-UI-1 MUST show, while a sketch is open, a toggle button of 24 × 24 px at 100 % interface scale, growing with the scale, at the right end of the hint bar after the mark filter and the Guided · Standard switch, picturing a small solid box without words.
C2: A-UI-1 MUST give the toggle the tooltip "Hide bodies: see only the sketch" while the bodies are shown and "Show bodies: see the sketch on the model" while they are hidden, shown when the pointer rests on it and when the keyboard reaches it.
C3: A-REND-1 MUST leave every body of every part out of the view, so that none can be hovered or picked, while a sketch is open and the toggle is off, and keep the sketch, its grid, its projected geometry and its marks.
C4: A-UI-1 MUST keep the camera, the active tool and the selection when the toggle is clicked.
C5: A-EVAL-1 MUST rebuild the model after each change of the open sketch whether the bodies are shown or not.
C6: A-REND-1 MUST show the bodies while the Project tool or From part is active, and leave them out again when it ends while the toggle is off.
C7: A-UI-1 MUST store the choice per member, and not in the project, start a new member with the bodies shown, and apply it to every sketch opened afterwards.
C8: A-REND-1 MUST show the bodies outside sketch mode, whatever the choice is.
C9: A-UI-1 MUST give the toggle the accessible name "Show bodies" with its on or off state, put it in the tab order after the mark filter, and draw it on with a frame and a background and off without them.
V1: A sketch on a body is opened with the bodies shown and hidden; the bodies in the view, the camera, the tool, the rebuilt model and the member's setting are read after each click and after reopening.
<!-- file: TC-1.md -->
---
id: TC-1
title: The button and its words
verifies: [C1, C2, C9]
---

Framework: Qt Test.

**Given** Sketch 1 open on the top face of a 100 × 60 × 20 mm extrude, at 100 % and at 200 % interface scale.

**When** the hint bar is read, the pointer rests on the button, Tab reaches it, and it is clicked.

**Then** the button is 24 × 24 px (48 × 48 px at 200 %), at the right end of the hint bar after the mark filter and the Guided · Standard switch, with a picture and no text, named "Show bodies" and on, framed and filled; its tooltip reads "Hide bodies: see only the sketch" by pointer and by keyboard; after the click it is off, without frame or background, and its tooltip reads "Show bodies: see the sketch on the model".
<!-- file: TC-2.md -->
---
id: TC-2
title: Only the sketch stays
verifies: [C3, C4, C8]
---

Framework: Qt Test.

**Given** Sketch 1 of TC-1 open with a rectangle, one projected edge, the Line tool on and one line selected.

**When** the button is clicked, the pointer rests over where the body was, and then Finish sketch is clicked.

**Then** the view holds no body and hovering there highlights nothing; the grid, the rectangle, the projected edge and the marks are drawn; the camera, the Line tool and the selection are as before; after Finish sketch the body is drawn in the Model workspace.
<!-- file: TC-3.md -->
---
id: TC-3
title: The model follows while hidden
verifies: [C5]
---

Framework: Qt Test.

**Given** Sketch 1 of TC-1, which an extrude of 20 mm uses, open with the bodies hidden.

**When** the rectangle's 60 mm dimension is changed to 80 mm, the rebuild ends, and the button is clicked.

**Then** the body shown is 100 × 80 × 20 mm, with no rebuild started by the click.
<!-- file: TC-4.md -->
---
id: TC-4
title: Project shows the bodies
verifies: [C6]
---

Framework: Qt Test.

**Given** Sketch 1 of TC-1 open with the bodies hidden.

**When** Project is started, an edge of the body is clicked, and Esc ends the tool.

**Then** the bodies show while Project is on and the edge can be picked; after Esc they are left out again and the button is still off.
<!-- file: TC-5.md -->
---
id: TC-5
title: The choice is the member's
verifies: [C7]
---

Framework: Qt Test.

**Given** member Ana who hid the bodies, and member Ben with a new profile, and a project with two sketches.

**When** Ana opens the second sketch, and another project; Ben opens the first sketch; the project file is compared with the one before.

**Then** Ana's sketches open with the bodies hidden, in both projects; Ben's opens with the bodies shown; the project file holds nothing of the choice.
<!-- file: prose.md -->
**Requirement.** While a sketch is open, a small button at the right end of the hint bar hides the solid model and shows it again. With the bodies hidden only the sketch is on screen: its grid, its projected edges and its marks. Nothing else changes: the camera, the tool and the selection stay, and the model is still rebuilt after every change, so it is current when it comes back. Project and From part need the bodies to pick from, so they show them while they are on. The choice is the member's, like the mark filter: it holds for every sketch and project, starts with the bodies shown, and never goes into the project file. Outside a sketch the bodies are always shown.

**Rationale.** Editing a sketch with the model updating live is useful, but the solid can be in the way of the drawing (SRC-37). The button sits with the other sketch display switches in the hint bar; the row under the view cube holds the view controls that work everywhere (R-VIEW-015). It has no key, as in a sketch plain letters start tools (UXR-SKETCH-002).

**Verification.** A sketch on a body is opened with the bodies shown and hidden; the bodies in the view, the camera, the tool, the rebuilt model and the member's setting are read after each click and after reopening.

- TC-1 (Qt Test): The button and its words.
- TC-2 (Qt Test): Only the sketch stays.
- TC-3 (Qt Test): The model follows while hidden.
- TC-4 (Qt Test): Project shows the bodies.
- TC-5 (Qt Test): The choice is the member's.
