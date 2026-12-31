---
id: SCR-MODEL-01
title: Model workspace
status: active
version: pending
rev: 16
area: MODEL
maturity: draft
serves: [F-TYPE-1 (E3), F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4 I5), F-APP-6 (E1 E2 E6 I4 I6 S6)]
satisfies: [F-HIST-2.AC4, F-HIST-2.AC7, F-SKT-1.AC7, F-SKT-1.AC10, F-APP-6.AC1, F-APP-6.AC2, F-APP-6.AC4, F-APP-6.AC5, F-APP-6.AC6]
source: [SRC-41, SRC-40, SRC-38, SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
hash: cb9cf8bd0778
pins: [definition@0.12.4]
refs: [DLG-EXPORT-05, DLG-MODEL-01, SCR-SHELL-05]
---

E1: Model tree | the project's parts, bodies and sketches | each body row has its name, process chip, and show/hide; a part row has the usual arrow that opens and closes it on a single click; a double-click on a row's name renames it in place (I6); a reference has a lock icon, its file's name in the tooltip, and grey letters while it is hidden.
E2: Row menu | right-click a row of E1 or of the Sketches tab | for a sketch: Edit sketch, Tags…, Rename (F2), Delete; for a part: Rename (F2), Delete; for a step: Edit, Rename (F2), Delete; for a reference: Move… (DLG-EXPORT-05), Hide or Show, Rename (F2), Delete, where Hide is for the view only: it is not saved and no undo step; Edit and Delete of a step and of a sketch do what they do in the history bar's menu, and Delete of a part takes it away at once as one undo step, or shows why not.
E3: Toolbar | tools that fit the selection: the common tools, then the project type's own (SCR-SHELL-05.E2) | with nothing selected it shows Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure, then the type's own tools.
E4: Viewport | the active part | hover highlights, click selects, double-click takes the smooth chain or the whole body, Shift adds.
E5: Last good model banner | a strip above the viewport, which gets that much lower, while a step of any part is not built | "Showing the last good model · Shell 1 needs attention", under it the reason and what to do, with Fix; for several failed steps "Shell 1 and 2 more need attention"; without a last good model only "Shell 1 needs attention".
E6: Properties panel | the active tool, or the selected part, sketch or step | for the active tool its fields, then OK and Cancel, with the keyboard in the first field once what the tool works on is picked or a step is opened; for one selected part, sketch or step a "Name" field at the top, which renames it as I6 does when Enter is pressed or the field is left, and Esc puts the old name back; with several selected the field is not shown.
E7: Sketch in place | the selected sketch, while no sketch is open | its plane as a rectangle in the plane colour, filled at 12 % with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side (an empty sketch: the size of the origin planes, about its origin); its shapes in the accent colour, closed regions lightly filled; at its origin a red X and a green Y arrow and a blue arrow along its normal, on the side a positive extrude goes, each 40 px long; under the rectangle's corner nearest the bottom of the screen (above it where there is no room), centred, the label in the small font on a rounded box of the background colour, such as "Sketch 1 · on Side 1 of Extrude 1", in the words the core gives the face; what a body hides of it is drawn dashed at half strength.
S1: empty part: the viewport shows the three origin planes and "Click a plane and press S to sketch, or drag in a part from the library".
S2: rebuilding: a thin progress line at the lower edge of the toolbar after 300 ms, filled by the steps that are done; the model stays usable; a tool whose step is being built stays open with "Building the step…" until it is done, so that a step that fails can be put right.
S3: a step failed: E5; the tree marks the part and the step with a warning triangle, and the steps that wait for it with a dashed circle; the tooltips give the reason.
S4: a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to check", which opens DLG-MODEL-01; while another step has failed it is not said.
S5: a sketch selected: a sketch row in E1 or a card in the Sketches tab is selected → E7 shows; the camera does not move.
S6: renaming: a name field over the row of E1 or the Sketches tab, the whole name selected → while the name is empty, or another part (for a part) or another sketch or step of the project has it, a line under the field says why, such as "A name can't be empty" or "Another sketch is called Hinge holes", and Enter keeps the field open
I1: entry: the Model tab, or Ctrl/Cmd+1.
I2: selecting a face, a body or a step selects it everywhere: tree, viewport and History bar.
I3: Fix in E5 opens DLG-MODEL-01 for the first failed step.
I4: a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds another or takes a selected one out again, each with its own E7, in the model tree or the Sketches tab; at most two selected sketches are drawn at a time, a third is left out; it ends only on Esc, on another selection (a click on a part, or a box that encloses or crosses one), on Shift+click on it, or from E1 and the Sketches tab; a click or a box on empty space or on anything that is not a part keeps it, including a click or a box on E7 itself (I5); in E1 and the Sketches tab a double-click on the name renames it (I6), and Enter on the row or Edit sketch in E2 opens the sketch, which ends it; a double-click on E7 opens it (I5); leaving a sketch (Finish sketch, Esc, another workspace) selects that sketch again, so it is marked in E1 and the Sketches tab and drawn as E7.
I5: in the viewport, E7 of a selected sketch takes the pointer: its curves within 6 px, its filled regions and its label everywhere, its plane rectangle only where no body is under the pointer; hovering them draws the sketch's curves 3 px wide in the hover colour; a click selects that sketch alone and keeps it drawn, Shift+click takes it out of the selection, a double-click opens it; a body face that hides them (drawn dashed) takes the pointer first.
I6: a double-click on the name of a row of E1 or the Sketches tab, F2 on the selected row, or Rename in E2 → S6; Enter keeps a valid new name as one undo step, and the same name closes the field with no undo step; Esc, a click elsewhere or the focus leaving the field keeps the old one; the new name shows at once in E1, the Sketches tab, the history bar, E7's label and E6; a single click on a part's arrow only opens or closes it
A1: in the viewport, arrow keys step through faces and edges of the hovered body, and each is named ("Top face of Extrude 1").
