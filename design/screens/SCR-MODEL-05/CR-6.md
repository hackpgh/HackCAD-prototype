---
id: SCR-MODEL-05.CR-6
target: SCR-MODEL-05
kind: revision
version: pending
date: 2026-12-30
issue: "#424"
summary: "as built (#424): a sketch on a face catches the corners of the body, and seven rough edges of the tutorials"
pins: [definition@0.12.4]
from: e266f0cbae1e
to: 287e18f7c6a0
---

## Clauses

@ E6 edit
~ Operation | New body, Join, Cut, Intersect, in a drop-down | on a sketch that lies on a face of a body, preselected from the side the extrude goes to (Join out of the body, Cut into [-it)-]{+it), whether it is dragged or typed,+} until one is chosen in the list; a cut shows its icon on the value.
@ I3 edit
~ dragging into the [-body-]{+body, or typing a distance with a minus,+} switches Join to Cut; dragging out{+ or typing without it+} switches back; an operation picked by hand is not changed by [-dragging.-]{+either.+} A drag moves in steps that fit the zoom (0.1, 0.5, 1 or 5 mm; 1/32, 1/16, 1/8 or 1/4 in) and puts the focus in the distance, so typing replaces the dragged value.
@ I4 edit
~ Enter or OK commits and selects the new [-step;-]{+step, and the toolbar then still offers the tools for its body; the panel stays until the step is built, with "Building the step…" in it after 300 ms;+} Esc cancels the tool, after it has closed the properties where they lie over the view in a narrow window.

## Files

(none)
