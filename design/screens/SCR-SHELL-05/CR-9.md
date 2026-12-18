---
id: SCR-SHELL-05.CR-9
target: SCR-SHELL-05
kind: revision
version: 0.12.0
date: 2026-12-18
issue: "#243"
summary: "SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths) as well as 3D print; not common to every type; Shell stays with 3D print"
pins: [definition@0.6.0]
from: 65b3328edf9a
to: ef7b77730b13
---

## Clauses

@ E2 edit
~ Tools of the current set | the selection, the common tools and the type profile | only those that apply; in the Model set first the common tools, Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine, Measure, then the type's own, such as Cut from stock, Joinery, [-Arrange and-]{+Arrange,+} Exploded view {+and Text +}in [-Woodworking,-]{+Woodworking (Text also in 3D print),+} each once; a separator between groups

## Files

(none)
