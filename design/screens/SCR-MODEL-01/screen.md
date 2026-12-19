---
id: SCR-MODEL-01
title: Model workspace
status: active
version: 0.13.3
rev: 10
area: MODEL
maturity: draft
serves: [F-TYPE-1 (E3), F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4 I5)]
satisfies: [F-HIST-2.AC4, F-HIST-2.AC7, F-SKT-1.AC7, F-SKT-1.AC10]
source: [SRC-40, SRC-38, SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
hash: 3f96dde89119
pins: [definition@0.8.0]
refs: [DLG-MODEL-01, SCR-SHELL-05]
---

E1: Model tree | the project's parts, bodies and sketches | each body row has its name, process chip, and show/hide.
E2: Body row menu | right-click a body | Rename, Hide, Make a copy, Combine…, Split…, Delete.
E3: Toolbar | tools that fit the selection: the common tools, then the project type's own (SCR-SHELL-05.E2) | with nothing selected it shows Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure, then the type's own tools.
E4: Viewport | the active part | hover highlights, click selects, double-click takes the smooth chain or the whole body, Shift adds.
E5: Last good model banner | a strip above the viewport, which gets that much lower, while a step of any part is not built | "Showing the last good model · Shell 1 needs attention", under it the reason and what to do, with Fix; for several failed steps "Shell 1 and 2 more need attention"; without a last good model only "Shell 1 needs attention".
E6: Properties panel | the active tool or the selected step | fields, then OK and Cancel.
E7: Sketch in place | the selected sketch, while no sketch is open | its plane as a rectangle in the plane colour, filled at 12 % with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side (an empty sketch: the size of the origin planes, about its origin); its shapes in the accent colour, closed regions lightly filled; at its origin a red X and a green Y arrow and a blue arrow along its normal, on the side a positive extrude goes, each 40 px long; under the rectangle's corner nearest the bottom of the screen (above it where there is no room), centred, the label in the small font on a rounded box of the background colour, such as "Sketch 1 · on Side 1 of Extrude 1", in the words the core gives the face; what a body hides of it is drawn dashed at half strength.
S1: empty part: the viewport shows the three origin planes and "Click a plane and press S to sketch, or drag in a part from the library".
S2: rebuilding: a thin progress line at the lower edge of the toolbar after 300 ms, filled by the steps that are done; the model stays usable.
S3: a step failed: E5; the tree marks the part and the step with a warning triangle, and the steps that wait for it with a dashed circle; the tooltips give the reason.
S4: a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to check", which opens DLG-MODEL-01; while another step has failed it is not said.
S5: a sketch selected: a sketch row in E1 or a card in the Sketches tab is selected → E7 shows; the camera does not move.
I1: entry: the Model tab, or Ctrl/Cmd+1.
I2: selecting a face, a body or a step selects it everywhere: tree, viewport and History bar.
I3: Fix in E5 opens DLG-MODEL-01 for the first failed step.
I4: a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds another or takes a selected one out again, each with its own E7, in the model tree or the Sketches tab; at most two selected sketches are drawn at a time, a third is left out; it ends only on Esc, on another selection (a click on a part, or a box that encloses or crosses one), on Shift+click on it, or from E1 and the Sketches tab; a click or a box on empty space or on anything that is not a part keeps it, including a click or a box on E7 itself (I5); a double-click opens the sketch, which ends it; leaving a sketch (Finish sketch, Esc, another workspace) selects that sketch again, so it is marked in E1 and the Sketches tab and drawn as E7.
I5: in the viewport, E7 of a selected sketch takes the pointer: its curves within 6 px, its filled regions and its label everywhere, its plane rectangle only where no body is under the pointer; hovering them draws the sketch's curves 3 px wide in the hover colour; a click selects that sketch alone and keeps it drawn, Shift+click takes it out of the selection, a double-click opens it; a body face that hides them (drawn dashed) takes the pointer first.
A1: in the viewport, arrow keys step through faces and edges of the hovered body, and each is named ("Top face of Extrude 1").
