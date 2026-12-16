---
id: SCR-MODEL-01
title: Model workspace
status: active
version: 0.8.7
rev: 2
area: MODEL
maturity: draft
serves: [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2)]
satisfies: [F-HIST-2.AC4, F-HIST-2.AC7]
source: [SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14]
hash: 1d3fa000ca1c
pins: [definition@0.4.3]
refs: [DLG-MODEL-01]
---

E1: Model tree | the project's parts, bodies and sketches | each body row has its name, process chip, and show/hide.
E2: Body row menu | right-click a body | Rename, Hide, Make a copy, Combine…, Split…, Delete.
E3: Toolbar | tools that fit the selection, in the order of the project type | with nothing selected it shows Sketch, Extrude, Revolve, Fillet, Hole, Shell, Pattern, Mirror, Insert part.
E4: Viewport | the active part | hover highlights, click selects, double-click takes the smooth chain or the whole body, Shift adds.
E5: Last good model banner | a strip above the viewport, which gets that much lower, while a step of any part is not built | "Showing the last good model · Shell 1 needs attention", under it the reason and what to do, with Fix; for several failed steps "Shell 1 and 2 more need attention"; without a last good model only "Shell 1 needs attention".
E6: Properties panel | the active tool or the selected step | fields, then OK and Cancel.
S1: empty part: the viewport shows the three origin planes and "Click a plane and press S to sketch, or drag in a part from the library".
S2: rebuilding: a thin progress line at the lower edge of the toolbar after 300 ms, filled by the steps that are done; the model stays usable.
S3: a step failed: E5; the tree marks the part and the step with a warning triangle, and the steps that wait for it with a dashed circle; the tooltips give the reason.
S4: a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to check"; while another step has failed it is not said.
I1: entry: the Model tab, or Ctrl/Cmd+1.
I2: selecting a face, a body or a step selects it everywhere: tree, viewport and History bar.
I3: Fix in E5 opens DLG-MODEL-01 for the first failed step; until that dialog exists, Fix is disabled and its tooltip says so.
A1: in the viewport, arrow keys step through faces and edges of the hovered body, and each is named ("Top face of Extrude 1").
