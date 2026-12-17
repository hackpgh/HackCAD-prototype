---
id: R-FEAT-022
title: Make a two-part enclosure in one go
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 22
requires: [R-FEAT-013, R-FEAT-021]
source: [F-FEAT-4.AC5]
constrained_by: [A-EVAL-1, A-DOC-1, A-UI-1, A-PRM-1, M-FEAT-1]
design: [SCR-MODEL-10.E6, SCR-MODEL-10.E7, SCR-MODEL-10.E8, SCR-MODEL-10.S3, SCR-MODEL-10.I3]
hash: 5d204e73c69a
pins: [specification@0.10.15]
---

C1: A-DOC-1 MUST add the steps Shell, Split and Lip, in this order, as one group and one undo step from one panel.
C2: A-EVAL-1 MUST hollow the body without an opening, split it at the given height, and name the halves Front shell and Back shell.
C3: A-EVAL-1 MUST make the lip on the inner side of the wall of one half, (wall − clearance) ÷ 2 thick and as high as the wall is thick, and the groove in the other half with the clearance beside and above the lip.
C4: A-EVAL-1 MUST put the lip on the back shell and use printer.slip as clearance by default.
C5: A-EVAL-1 MUST return an error when the lip would be thinner than the printer's nozzle width, and name the smallest wall that works.
C6: A-UI-1 MUST show the upper half lifted in the preview and let each step of the group be edited by itself afterwards.
V1: The night light's case is made and measured in section.
