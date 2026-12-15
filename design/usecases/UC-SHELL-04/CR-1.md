---
id: UC-SHELL-04.CR-1
target: UC-SHELL-04
kind: revision
version: 0.6.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): realizes F-VIEW-1.UC-3; free rotation with the axis widget (X3) and navigation without a middle button (X4)"
pins: [definition@0.4.0]
from: d101da13fa73
to: f8dc2437f2c9
---

## Clauses

@ meta.realizes
- [F-VIEW-1.UC-1, F-VIEW-1.UC-2, F-VIEW-2.UC-1, F-VIEW-3.UC-1]
+ [F-VIEW-1.UC-1, F-VIEW-1.UC-2, F-VIEW-2.UC-1, F-VIEW-3.UC-1, F-VIEW-1.UC-3]
@ meta.satisfies
- [F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-2.AC1, F-VIEW-3.AC2]
+ [F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC7, F-VIEW-2.AC1, F-VIEW-3.AC2]
@ meta.source
- [SRC-20#p13, SRC-18#p28, SRC-16#p34]
+ [SRC-20#p13, SRC-18#p28, SRC-16#p34, SRC-34]
@ X3 insert after X2
+ S1 — the part has features on many sides → the member shows the axis widget with the switch under the cube, drags it to turn the part over or tilt it, and clicks an axis ball to go back to an upright view (SCR-SHELL-06.I10, SCR-SHELL-06.I11)
@ X4 insert after X3
+ S1 — no middle button, such as on a trackpad → the member scrolls with Option (Alt) to orbit and with Control to pan, drags with Option (Alt), or turns on "Orbit" or "Pan" and drags (SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I13)

## Files

(none)
