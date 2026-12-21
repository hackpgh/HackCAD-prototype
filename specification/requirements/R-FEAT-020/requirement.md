---
id: R-FEAT-020
title: Make an idler end from a mirrored motor mount
status: active
version: 0.14.5
rev: 1
page: REQ.FEAT
slot: reqs
order: 20
requires: [R-FEAT-019, R-FEAT-016]
source: [F-FEAT-6.AC4]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-11.E11, SCR-MODEL-11.S5]
hash: 7fe499915a55
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST replace, in the copy only, the motor's bore and mounting holes by one slot for the idler's bolt, centred on the motor shaft and parallel to the belt.
C2: A-EVAL-1 MUST make the slot 10 mm long between its centres by default and as wide as the clearance hole of the idler's bolt, M5 by default.
C3: A-DOC-1 MUST store this as its own step after the mirror, so that the copy still follows every other change of the original.
C4: A-UI-1 MUST offer the action only on a mirrored copy that contains the holes of a motor footprint, and say why when it is grey.
V1: The original and the copy are compared before and after.
