---
id: R-VIEW-015
title: Icon buttons under the corner widget
status: active
version: 0.9.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 15
source: [F-VIEW-1.C2, F-VIEW-1.AC7, F-VIEW-1.AC8, SRC-35]
constrained_by: [A-UI-1]
design: [SCR-SHELL-06.E2, SCR-SHELL-06.E8, SCR-SHELL-06.E9, SCR-SHELL-06.E10, SCR-SHELL-06.E11, SCR-SHELL-06.I14, SCR-SHELL-06.A3, SCR-SHELL-06.A4]
requires: [R-VIEW-002, R-VIEW-013, R-VIEW-014]
hash: e7ca6f5cf78e
---

C1: A-UI-1 MUST show the corner widget's switch, "Pan", "Orbit" and the projection button, in this order, in one row as pictures without words.
C2: A-UI-1 MUST place the row at most 4 px below the view cube or the axis widget and centred on it within 1 px, and keep it inside the viewport in one row at every interface scale and at the smallest window.
C3: A-UI-1 MUST make each button 24 × 24 px at 100 %, with at most 4 px between two, growing with the interface scale.
C4: A-UI-1 MUST draw a button without frame and background until it is hovered, focused or on, and a button that is on with both a frame and a background.
C5: A-UI-1 MUST picture on the switch the widget that a click brings, and on the projection button the projection that is on.
C6: A-UI-1 MUST show a tooltip when the pointer rests on a button and when the keyboard reaches it, saying what a click does and its key or gesture in the words of SCR-SHELL-06, with Option on macOS and Alt on Windows and Linux.
C7: A-UI-1 MUST leave out of a tooltip a key that does something else at the moment, such as O while a sketch is open.
C8: A-UI-1 MUST give the buttons the accessible names "Show axes" or "Show view cube", "Pan", "Orbit", and "Perspective" or "Orthographic", and put them in the tab order after the corner widget in the order of the row.
C9: A-UI-1 MUST keep the pictures at a contrast of at least 3:1 to the viewport behind them, the model included, in the light, dark and high contrast themes.
V1: A word stands on one of the buttons, or a member cannot find out what one does without clicking it.
<!-- file: TC-1.md -->
---
id: TC-1
title: One small row under the widget
verifies: [C1, C2, C3, C4, C5, C9]
---

Qt Test, shell.

**Given** a project with a box, zoomed in so that it lies behind the row, in the light, dark and high contrast themes.
**When** the corner is read and drawn with the cube and with the axes, at 100 % and 200 % and at the smallest window; then the pointer rests on "Pan", "Pan" is turned on, and the projection changes.
**Then** the four buttons stand in one row in the order switch, Pan, Orbit, projection, inside the viewport, at most 4 px under the widget and centred on it within 1 px, 24 × 24 px at 100 % and 48 × 48 px at 200 %, with no text; a button at rest has no frame and no background, and "Pan" while on has both; the switch shows the other widget and the projection button the projection that is on; and every picture has a contrast of at least 3:1 to what is behind it.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tooltips and names
verifies: [C6, C7, C8]
---

Qt Test, shell.

**Given** the cube showing and the perspective view.
**When** the pointer rests on each button; then each is reached with Tab; then the switch and the projection button are clicked; then a sketch is opened.
**Then** each shows the tooltip of SCR-SHELL-06 for its state, by pointer and by keyboard, with Option on macOS and Alt elsewhere; the names are "Show axes", "Pan", "Orbit" and "Perspective", and after the clicks "Show view cube" and "Orthographic"; Tab goes through them in the order of the row after the widget; and while the sketch is open the projection button's tooltip does not name O.
<!-- file: prose.md -->
**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a box in perspective or with parallel edges. They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same.

**Rationale.** The first build had buttons with words in three rows. The developer found them overly large and distracting (SRC-35). The view belongs to the model; the words are only needed until a member knows the pictures.

C9 is there because buttons without a background may have the model behind them: a thin outline in the background's colour around the picture is one way to meet it. The display mode button of R-VIEW-007 joins the row when it is built.

**Verification.** Qt Test reads positions, sizes, names and tooltips, and the contrast from a rendered picture.
