---
id: SCR-SHELL-04.CR-4
target: SCR-SHELL-04
kind: revision
version: 0.11.0
date: 2026-12-18
issue: 242
summary: "SRC-38 (#242): the units show the ground grid's step (E2)"
pins: [definition@0.5.1]
from: 3216577ed5d1
to: 9286c248362f
---

## Clauses

@ meta.serves
- [F-TYPE-3, F-APP-1 (E2), F-APP-2 (E1 S1 S2)]
+ [F-TYPE-3, F-APP-1 (E2), F-VIEW-1 (E2), F-APP-2 (E1 S1 S2)]
@ meta.satisfies
- [F-APP-1.AC2, F-APP-2.AC4]
+ [F-APP-1.AC2, F-APP-2.AC4, F-VIEW-1.AC15]
@ meta.source
- [SRC-16#p5, SRC-16#p10, SRC-16#p13, SRC-15#p39, SRC-25#p6, SRC-27#p3]
+ [SRC-16#p5, SRC-16#p10, SRC-16#p13, SRC-15#p39, SRC-25#p6, SRC-27#p3, SRC-38]
@ E2 edit
~ Units and precision, such as "mm · 0.01" or "in · [-1/32"-]{+1/32", followed while the ground grid shows by its step, such as "mm · 0.01 · grid 10 mm" or "in · 1/32 · grid 1 in" (SCR-SHELL-06.E12)+} | the document {+and the camera +}|{+ the step changes with the zoom;+} a click opens a menu: "Millimetres", "Inches (fractions)", "Inches (decimals)"

## Files

(none)
