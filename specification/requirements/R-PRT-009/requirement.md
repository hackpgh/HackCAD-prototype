---
id: R-PRT-009
title: The Print tab
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 9
source: [F-PRT-3.C1, F-PRT-3.C4, F-PRT-2.C3]
constrained_by: [A-UI-1, A-DOC-1]
design: [SCR-PRINT-01.E1, SCR-PRINT-01.E4, SCR-PRINT-01.S1, SCR-PRINT-01.I1, SCR-PRINT-02.E4, SCR-PRINT-02.I1, SCR-PRINT-02.I2, SCR-PRINT-02.S1, SCR-PRINT-02.A1]
requires: [R-PRT-003, R-PRT-005, R-PRT-006, R-PRT-008]
hash: 0e4f13c2d84a
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show on the Print tab the printer, the filament list, the list of bodies with the process print and their quantities, and the plates.
C2: A-UI-1 MUST offer Orient, Supports, Pack (Auto or Pack variants) and Export 3MF, and disable each with a reason when it cannot run: Orient without a selected body, the others without a body to print or without a printer.
C3: A-DOC-1 MUST store a print quantity on each body, a whole number from 1 to 999, 1 by default; 0 is refused with the advice to change the process instead.
C4: A-UI-1 MUST show "Nothing to print yet" with a way to the Model tab when no body has the process print.
C5: A-UI-1 MUST keep the selection when the member changes between the Model and Print tabs, and show the selected body on its plate.
V1: The tab shows the project's state in the empty, normal and no-printer cases, and the quantity reaches the plates.
