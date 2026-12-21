---
id: R-MACH-009
title: Mirror warning and casting title block
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 9
source: [F-MACH-5.C7, F-MACH-5.C8, F-MACH-5.AC8]
constrained_by: [A-EVAL-1, A-UI-1, A-DRW-1, A-PROF-1]
design: [SCR-MACH-05.S4]
requires: [R-MACH-007, R-DRW-010]
hash: e2c415866895
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST report that a mirrored copy of a body with the process cast needs its own pattern, unless the body is its own mirror image within 0.01 mm.
C2: A-UI-1 MUST show this before the mirror is committed, with Rotate copy and Keep mirror, and mark a kept copy in the tree with "needs its own pattern".
C3: A-EVAL-1 MUST NOT report it for copies that are only moved or turned.
C4: A-PROF-1 MUST ship a drawing template "Casting" whose title block has the alloy with its temper and two general tolerances, machined ±0.1 mm and as-cast ±1 mm.
C5: A-DRW-1 MUST fill the alloy from the part's casting metal and let the member change both tolerances.
V1: Mirroring warns, turning does not, and the casting sheet has both tolerances.
