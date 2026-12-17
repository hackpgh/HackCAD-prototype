---
id: R-PRT-003
title: Bed check
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 3
source: [F-PRT-1.C5, F-PRT-1.AC3]
constrained_by: [A-PRT-1, A-UI-1, M-PRT-1]
design: [SCR-PRINT-01.E6, SCR-PRINT-01.S2]
requires: [R-PRT-001]
hash: a11962c11e93
pins: [specification@0.10.15]
---

C1: A-PRT-1 MUST compare the bounding box of every body with the print process, in its chosen orientation and turned 0° or 90° about the vertical, with the chosen printer's build volume, and report it as fitting when every side is at most the volume's plus 0.01 mm.
C2: A-PRT-1 MUST report, for a body that does not fit, each axis that is exceeded and the excess in mm.
C3: A-PRT-1 MUST say "fits if turned" for a body that fails in its orientation and fits in another of the six axis-aligned orientations.
C4: A-PRT-1 MUST redo the check after every change of a body, its orientation, its process or the printer.
C5: A-UI-1 MUST show the result in the status bar of the Model and Print tabs, and outline every body that does not fit in red.
C6: A-UI-1 MUST offer "Split for printing" and "Orient" with every result that does not fit.
C7: A-PRT-1 MUST report "Pick a printer to check the bed" when the project has no printer.
V1: Bodies at, just under and just over the limit are classified correctly, and the line changes with the model.
