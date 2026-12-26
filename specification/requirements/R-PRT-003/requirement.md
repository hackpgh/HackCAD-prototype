---
id: R-PRT-003
title: Bed check
status: active
version: pending
rev: 2
page: REQ.PRT
slot: reqs
order: 3
source: [F-PRT-1.C5, F-PRT-1.AC3]
constrained_by: [A-PRT-1, A-UI-1, M-PRT-1]
design: [SCR-PRINT-01.E6, SCR-PRINT-01.S2]
requires: [R-PRT-001]
hash: b9755be45ebe
pins: [specification@0.21.1]
refs: [A-PRT-1, A-UI-1, R-FAB-002]
---

C1: A-PRT-1 MUST compare the bounding box of every printed body of the project (R-FAB-002.C3), as modelled and turned 0° or 90° about the vertical, with the chosen printer's build volume, and report it as fitting when every side is at most the volume's plus 0.01 mm.
C2: A-PRT-1 MUST report, for a body that does not fit, each axis that is exceeded and the excess in mm, rounded to 0.01 mm.
C3: A-PRT-1 MUST say "fits if turned" for a body that fails in its orientation and fits in another of the six axis-aligned orientations.
C4: A-PRT-1 MUST redo the check after every change of a body or the printer, once the model has been rebuilt.
C5: A-UI-1 MUST show the result in the status bar of the Model and Print tabs of a 3D print project, for the first body that does not fit with the number of others that do not, and outline every body that does not fit in red.
C6: A-UI-1 MUST offer "Split for printing", which starts the Split tool on the first body that does not fit, and "Orient", unavailable with "Comes in a later version", with every result that does not fit.
C7: A-PRT-1 MUST report "Pick a printer to check the bed" when the project has no printer.
V1: Bodies at, just under and just over the limit are classified correctly, and the line changes with the model.
