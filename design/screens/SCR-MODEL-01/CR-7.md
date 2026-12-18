---
id: SCR-MODEL-01.CR-7
target: SCR-MODEL-01
kind: revision
version: 0.11.0
date: 2026-12-18
issue: 243
summary: "SRC-38 (#243): the toolbar's tools with nothing selected are the common tools, then the type's own (E3)"
pins: [definition@0.5.1]
from: f104872915d2
to: 7f641427628d
---

## Clauses

@ meta.serves
- [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4 I5)]
+ [F-TYPE-1 (E3), F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4 I5)]
@ E3 edit
~ Toolbar | tools that fit the [-selection, in-]{+selection:+} the [-order-]{+common+} [-of-]{+tools, then+} the project [-type-]{+type's own (SCR-SHELL-05.E2)+} | with nothing selected it shows Sketch, Extrude, Revolve, [-Fillet,-]{+Sweep, Loft, Fillet and chamfer,+} Hole, [-Shell, -]Pattern, [-Mirror,-]{+Combine,+} [-Insert-]{+Measure,+} [-part.-]{+then the type's own tools.+}

## Files

(none)
