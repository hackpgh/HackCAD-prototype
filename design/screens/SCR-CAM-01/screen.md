---
id: SCR-CAM-01
title: CAM workspace
status: active
version: pending
rev: 11
maturity: draft
area: CAM
kind: Workspace
serves: [F-CAM-1, F-CAM-2 (E3 E4 I4)]
satisfies: [F-CAM-1.AC1, F-CAM-1.AC2, F-CAM-1.AC6, F-CAM-2.AC1, F-CAM-2.AC5]
hash: 4c295831c90b
pins: [definition@0.12.4]
refs: [DLG-CAM-01, DLG-CAM-02, DLG-CAM-03, SCR-CAM-02, SCR-CAM-03]
---

E1: CAM toolbar | fixed | Job setup, Add setup, Face, Pocket, Contour, Spot, Drill, Bore, Tap, Countersink, Engrave, V-carve, Relief, Simulate, Post G-code, Setup sheet, and Import copper layers in an Electronics project; tools that need a job are unavailable until one exists, with the reason on hover. Each cut takes what is selected in the view; Relief and Post G-code are not built yet and say on hover that they come in a later version
E2: Job line | job | Machine name, blank size and a fit mark, such as "Shapeoko 3 XL · 21 × 15 in · fits"
E3: Setup list | job's setups and operations | Setup A, Setup B, each with the side that is up and its flip; operations in running order with number, name, bit and state; drag to reorder where the order is safe; right-click for Change cut…, Move up, Move down, Turn off or Turn on, and Delete
E4: Operation state mark | simulation and toolpath state | Ready (check mark) with its time, Calculating (spinner), Needs a bit (amber circle), Problem (red triangle), Out of date (clock)
E5: Zero marker | job zero | Three-colour axes with the word Zero at the chosen point on the stock; drag it to another corner, edge middle or centre
E6: Stock outline | job stock | Translucent blank around the part, with its size on hover
E7: Toolpaths | operations | Blue lines for cuts and dotted lines for moves above the stock; with an operation selected the others are faded and amber crosses mark where its bit does not get in; with a setup selected all of its paths are drawn at full strength
E8: Export side | setup | In a setup's right-click menu: Change setup…, Export side as DXF…, Export side as SVG… and Delete; the drawing has the side as seen from above, with a layer per depth and the pins on one of their own
E9: Job buttons | job | Below the setup list Plan a cut, and Cuts from the model while shapes that this side reaches have no cut yet, with a line that counts them; Change, New job and Delete; the time, the notes and the problem of the selected cut in one line above them; with more than one job, a list of the jobs above the job line
E10: Tools of the job | job | Below the setup list, each bit that the cuts use with its number, such as T1 1/4 in flat upcut; with a gap in the numbers the line which are skipped and Renumber tools; when the job was posted before that, the line that the posted files no longer match and have to be posted again
S1: state empty: no job → "No job yet. A job tells HackCAD which machine and blank you are using · click Job setup" with a Job setup button
S2: state ready: job and toolpaths exist → setups listed and toolpaths drawn
S3: state calculating: toolpaths are being made → spinner on the affected rows; the rest stays usable
S4: state out of date: the model or job changed after simulation → an amber line "Changed since the last simulation" with Simulate
S5: state problem: an operation cannot be made → red triangle, a one-line reason and a button that opens the operation
S6: state machine missing: no library holds the job's machine → "This machine is not in your library. Choose another one in Job setup." below the job line
S7: state no operations: a job without an operation → one line below the setup list: "No cuts yet. Plan a cut chooses what to cut, the bit and the speeds."; shapes that only the other side reaches are named, with Add setup as the way to them
S8: state earlier cuts count: a setup before makes the blank thinner, cuts the zero away or takes tabs off → an amber line above that of the selected cut while the setup or one of its cuts is chosen, such as "Cut first what comes before: Face in setup A takes 3 mm off the blank. This setup counts on the 12 mm that are left."; several cuts that do it together are named together; where the thickness cannot be told, the line says why, on which thickness the setup counts, how thin or thick the blank may be and "Measure it before you cut."; the blank in the view has the thickness that the setup counts on
I1: entry: the CAM tab (Ctrl/Cmd+4); a face selected in Model is already selected for a new operation; a new job gets the cuts of its model at once
I2: A double-click on an operation, Enter, its menu, or Plan a cut opens SCR-CAM-02; Job setup opens DLG-CAM-01; Add setup and Change setup… open DLG-CAM-02
I3: Simulate opens SCR-CAM-03; Post G-code opens DLG-CAM-03
I4: Moving an operation that must come first (pin holes) or last (the outline) is refused with the reason, such as "The outline is cut last, while the blank still holds the part."
I5: A setup that is the only one of its job cannot be deleted; the reason is on hover
A1: The setup list is a tree reached with Tab; arrow keys move, Enter opens, Alt+Up and Alt+Down reorder
A2: The state mark's words are read out with the operation, such as "Pocket, T-track, needs a bit"
