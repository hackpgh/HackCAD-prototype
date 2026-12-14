---
id: SCR-MODEL-01
title: Model workspace
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2)]
satisfies: [F-HIST-2.AC4, F-HIST-2.AC7]
source: [SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14]
hash: 2b379295ca82
pins: [definition@0.2.0]
---

E1: Model tree | the project's parts, bodies and sketches | each body row has its name, process chip, and show/hide.
E2: Body row menu | right-click a body | Rename, Hide, Make a copy, Combine…, Split…, Delete.
E3: Toolbar | tools that fit the selection, in the order of the project type | with nothing selected it shows Sketch, Extrude, Revolve, Fillet, Hole, Shell, Pattern, Mirror, Insert.
E4: Viewport | the active part | hover highlights, click selects, double-click takes the smooth chain or the whole body, Shift adds.
E5: Last good model banner | above the viewport while a step of the active part is not built | "Showing the last good model · Shell 1 needs attention", with Fix.
E6: Properties panel | the active tool or the selected step | fields, then OK and Cancel.
S1: empty part: the viewport shows the three origin planes and "Click a plane and press S to sketch, or drag in a part from the library".
S2: rebuilding: a thin progress line under the toolbar after 300 ms; the model stays usable.
S3: a step failed: E5; the tree marks the part with a warning triangle.
S4: a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to check".
I1: entry: the Model tab, or Ctrl/Cmd+1.
I2: selecting a face, a body or a step selects it everywhere: tree, viewport and History bar.
I3: Fix in E5 opens DLG-MODEL-01 for the first failed step.
A1: in the viewport, arrow keys step through faces and edges of the hovered body, and each is named ("Top face of Extrude 1").
<!-- file: prose.md -->
The Model workspace is the everyday view: tree on the left, viewport in the middle, properties on the right, history below. This item covers only what modelling adds to the common window frame.
