---
id: SCR-MODEL-01.CR-5
target: SCR-MODEL-01
kind: correction
version: 0.10.9
date: 2026-12-18
issue: "#232"
summary: "design audit (#232): as built — SCR-MODEL-01 E7 label place and I4 Shift+click; SCR-MODEL-05 not-built parts and failure texts; DLG-SKETCH-04 features and entry; DLG-MODEL-01 repair landed"
pins: [definition@0.5.1]
from: eafe4e99b3e6
to: 77f989154937
---

## Clauses

@ E7 edit
~ Sketch in place | the selected sketch, while no sketch is open | its plane as a rectangle in the plane colour, filled at 12 % with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side (an empty sketch: the size of the origin planes, about its origin); its shapes in the accent colour, closed regions lightly filled; at its origin a red X and a green Y arrow and a blue arrow along its normal, on the side a positive extrude goes, each 40 px long; [-beside-]{+under+} the rectangle's corner nearest the bottom of the screen {+(above it where there is no room), centred, +}the label {+in the small font on a rounded box of the background colour, such as +}"Sketch [-2-]{+1+} · on [-Top-]{+Side+} [-face-]{+1+} of Extrude [-1";-]{+1", in the words the core gives the face;+} what a body hides of it is drawn [-dashed.-]{+dashed at half strength.+}
@ I4 edit
~ a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds [-another,-]{+another or takes a selected one out again,+} each with its own [-E7;-]{+E7, in the model tree or the Sketches tab; at most two selected sketches are drawn at a time, a third is left out;+} a click on empty space, Esc or another selection ends it; a double-click opens the sketch, which ends it.

## Files

(none)
