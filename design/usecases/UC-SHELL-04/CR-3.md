---
id: UC-SHELL-04.CR-3
target: UC-SHELL-04
kind: revision
version: 0.14.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place by double-click in the model tree and Sketches tab, Name field in Properties, Enter or Edit sketch opens (UC-MODEL-13, SCR-MODEL-01, SCR-SKETCH-06, SCR-SKETCH-02, SCR-SKETCH-01); polygon section and plain typed fields (SCR-SKETCH-02 E8, SCR-SKETCH-01 E4 E16 I20); drag orbits, Option+drag pans, Shift+drag boxes, sideways scroll pans (SCR-SHELL-06, DLG-SHELL-03, UC-SHELL-04)"
pins: [definition@0.9.0]
from: f59fe73b9633
to: 4fb50f39d460
---

## Clauses

@ meta.satisfies
- [F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC7, F-VIEW-2.AC1, F-VIEW-3.AC2]
+ [F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC7, F-VIEW-1.AC16, F-VIEW-2.AC1, F-VIEW-3.AC2]
@ meta.source
- [SRC-20#p13, SRC-18#p28, SRC-16#p34, SRC-34]
+ [SRC-41, SRC-20#p13, SRC-18#p28, SRC-16#p34, SRC-34]
@ X4 edit
~ S1 — no middle button, such as on a trackpad → the member {+drags to orbit and drags with Option (Alt) to pan, moves two fingers sideways to pan and up or down to zoom, +}scrolls with Option (Alt) to [-orbit and with Control to pan, drags with Option (Alt),-]{+orbit,+} or turns on "Orbit" or "Pan" and drags (SCR-SHELL-06.I8, SCR-SHELL-06.I9, [-SCR-SHELL-06.I13)-]{+SCR-SHELL-06.I13, SCR-SHELL-06.I16)+}

## Files

(none)
