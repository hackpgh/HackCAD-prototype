---
id: SCR-MODEL-15
title: Print features
status: active
version: pending
rev: 4
area: MODEL
maturity: draft
serves: [F-FEAT-12]
satisfies: [F-FEAT-12.AC1, F-FEAT-12.AC2, F-FEAT-12.AC3, F-FEAT-12.AC4]
source: [SRC-18#p33, SRC-24#p9, SRC-24#p19]
hash: 2b3d55c32859
pins: [definition@0.11.2]
refs: [SCR-MODEL-09]
---

E1: Snap fit | Body with hook, Body with catch, Number, Width, Thickness, Overlap, then the shared Clearance row | the hooks are spread evenly along the edge the bodies share; dragging them is not built yet (I2).
E2: Living hinge | Body 1, Body 2, Thickness, Gap, and the note "PETG, PP or TPU last longer in a hinge than PLA." | the strip spans the edge the bodies share; Gap is measured between the bodies and read-only: moving a body changes it.
E3: Spring | Moving body, Fixed body, Type "Zigzag flexure", Turns, Travel, Pressed (the direction), Show (Released or Compressed), then the shared Clearance row | Show draws the spring as printed or pressed by the whole travel.
E4: Diffuser | Opening edge (named by the click, with a cross to clear it), Thickness, Inset, Material ("Translucent white" or a name typed in) | makes a new translucent body, named Diffuser, in the opening; until an edge is clicked the hint bar says "Click an edge round the opening to fill".
E5: Why line | one sentence under each value suggested by the printer profile | "0.4 mm: print-in-place gap for this printer".
E6: Test fit | button beside Clearance, in one Clearance row shared by Snap fit and Spring | opens the Fit tool (SCR-MODEL-09) on the first body.
S1: one body picked: the hint bar says "Now click the body it moves against".
S2: too thin: red ghost, "Thinnest this printer can make is 0.4 mm".
S3: no room for the travel: red ghost, "The spring needs 12 mm more room for this travel".
S4: opening not closed: red ghost, "Pick the edge of a closed opening".
I1: entry: one Print features tool on the 3D-print toolbar; its Make choice picks Snap fit, Living hinge, Spring or Diffuser; started with an edge selected and no body, it is on Diffuser with that edge.
I2: dragging in the viewport moves hooks or the spring along the edge; not built yet.
I3: Add on each of the four makes one Undo step; the clearance is filled in from the printer profile, and the row names the profile it came from; a hinge strip thinner than the nozzle width is refused (S2).
A1: sizes are listed as text as well as in the picture.
