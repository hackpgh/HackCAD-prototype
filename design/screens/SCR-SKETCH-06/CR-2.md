---
id: SCR-SKETCH-06.CR-2
target: SCR-SKETCH-06
kind: revision
version: 0.14.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place by double-click in the model tree and Sketches tab, Name field in Properties, Enter or Edit sketch opens (UC-MODEL-13, SCR-MODEL-01, SCR-SKETCH-06, SCR-SKETCH-02, SCR-SKETCH-01); polygon section and plain typed fields (SCR-SKETCH-02 E8, SCR-SKETCH-01 E4 E16 I20); drag orbits, Option+drag pans, Shift+drag boxes, sideways scroll pans (SCR-SHELL-06, DLG-SHELL-03, UC-SHELL-04)"
pins: [definition@0.9.0]
from: dd48c7ad59e7
to: fefb5b8eeff1
---

## Clauses

@ meta.serves
- [F-SKT-10, F-SKT-11 (E5 S3 S4)]
+ [F-SKT-10, F-SKT-11 (E5 S3 S4), F-APP-6 (I2 I4)]
@ meta.satisfies
- [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-11.AC3, F-SKT-11.AC4]
+ [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-APP-6.AC1, F-APP-6.AC6]
@ meta.source
- [SRC-15#p30, SRC-18#p21, SRC-28#p8, SRC-28#p9]
+ [SRC-41, SRC-15#p30, SRC-18#p21, SRC-28#p8, SRC-28#p9]
@ I2 replace
- double-click a card to edit the sketch
+ double-click the name on a card to rename the sketch in place, as SCR-MODEL-01.I6 says; F2 or Rename in the card's right-click menu (SCR-MODEL-01.E2) does the same
@ I4 insert after I2
+ Enter on the selected card, or Edit sketch in its right-click menu, opens the sketch for editing

## Files

(none)
