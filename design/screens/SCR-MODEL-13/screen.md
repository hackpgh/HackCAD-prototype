---
id: SCR-MODEL-13
title: Revolve, Sweep and Loft
status: active
version: 0.12.8
rev: 4
area: MODEL
maturity: draft
serves: [F-FEAT-1]
satisfies: [F-FEAT-1.AC5, F-FEAT-1.AC6, F-FEAT-1.AC7]
source: [SRC-18#p23, SRC-18#p33, SRC-24#p10, SRC-26#p7]
hash: c7919532290b
pins: [definition@0.8.1, design@0.13.4]
---

E1: Profile | picked region | Revolve and Sweep show how many regions are picked (1 region, 2 regions) with a cross that picks nothing; Sweep with none picked reads "Circle (or click a region)"; Loft takes two or more, each a region of its own sketch, in a list in order (named by the sketch, followed by · region 2 when it has several).
E2: Axis | a line of the profile's sketch, often its construction line, the sketch's own x or y, or the X, Y or Z line of the origin in its plane | Revolve only; shows the line's name ("Line 5", "Sketch x", "Y"), "Click a line or an axis" while none is picked; while Revolve is open the origin's lines are drawn in their colours through the model and the sketch's x and y through its origin; once the profile is picked the one under the pointer lights and a click takes it; a straight edge of a body cannot be picked yet.
E3: Angle | 360° by default | Revolve only; typed in a number field from 0.01° to 360° (tooltip "360° makes a whole turn"); the ghost turns as it is typed; no arrow to drag yet.
E4: Path | connected lines, arcs or splines of one sketch | Sweep only; shows "2 curves" with a cross that picks no path; edges of a body cannot be picked yet.
E5: Profile along the path | the words "Profile along the path" above the choices Follow the path (checked) and Keep upright | Sweep only.
E6: Follow face | switch with a face picker | Sweep only; keeps the profile on a curved face; not in the panel yet (the project file and the core have it).
E7: Circle Ø | quick round profile without a sketch, 10 mm by default | Sweep only; shown while no region is picked; while it is typed in, the value shows below it ("= 10 mm").
E8: Guide curves | optional | Loft only; not in the panel yet (the project file and the core have them).
E9: Operation | a list of New body, Join, Cut, Intersect | as for Extrude.
S1: missing input: the hint bar asks for the next pick: "Click a closed region to turn" and "Now click the axis" (Revolve; a click on nothing: "That is not an axis. Click a line of the sketch, its x or y, or the X, Y or Z line of the origin"; on an origin line out of the profile's plane: "Z does not lie in the plane of Sketch 1. Click an axis in it"), "Click a closed region, or click the path for a round profile" and "Now click the path" (Sweep), "Click a closed region: the first profile" and "Now click the next profile" (Loft); then "Enter adds the step · Esc cancels", for Sweep and Loft "Click more to add them · Enter adds the step · Esc cancels".
S2: profile crosses the axis: the ghost, thin lines of the profile turned through the angle, is drawn red, and the hint bar and the panel say "The profile crosses the axis"; Enter adds nothing.
S3: path too tight: red at the bend, "The path bends more tightly than the profile allows"; as built only the panel says why the step could not be built, and the step is taken back.
S4: loft profiles out of order: a thin line through the middles of the profiles, in order, is drawn, red when it turns back on itself, and the hint bar says "The profiles are out of order · Alt+Up and Alt+Down in the list move them"; matching points are not shown and cannot be dragged yet.
S5: added: the panel closes, the new body is selected and "Revolve 1 added" is announced; a step the core cannot build is taken back and the panel says why.
I1: entry: R for Revolve outside a sketch; Sweep and Loft on the toolbar of a machining project, and in the search and More elsewhere.
A1: the picks are listed in text, so that the order of loft profiles can be changed without the pointer: Alt+Up and Alt+Down move the chosen profile in the list.
