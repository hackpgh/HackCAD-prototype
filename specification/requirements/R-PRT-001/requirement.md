---
id: R-PRT-001
title: Printer profiles and the two that ship
status: active
version: 0.20.1
rev: 1
page: REQ.PRT
slot: reqs
order: 1
source: [F-PRT-1.C1, F-PRT-1.C2, F-PRT-1.AC1, F-PRT-1.AC2]
constrained_by: [A-PROF-1, A-UI-1, A-DOC-1, M-PRT-1]
design: [DLG-PRINT-01.E1, DLG-PRINT-01.E2, DLG-PRINT-01.S1, DLG-PRINT-01.E5, DLG-PRINT-01.I1, DLG-PRINT-01.I2, DLG-PRINT-01.I3, DLG-PRINT-01.A1]
hash: cb8e2e0dda52
pins: [specification@0.21.1]
refs: [A-DOC-1, A-PROF-1, A-UI-1]
---

C1: A-PROF-1 MUST load a printer profile with these fields: id, name, build volume X × Y × Z in mm, nozzle diameter in mm, number of filament slots, clearances, and the source of each number.
C2: A-PROF-1 MUST ship a profile "Prusa MK4" with build volume 250 × 210 × 220 mm, nozzle 0.4 mm and 1 slot.
C3: A-PROF-1 MUST ship a profile "Bambu P1S + AMS" with build volume 256 × 256 × 256 mm, nozzle 0.4 mm and 4 slots.
C4: A-PROF-1 MUST reject a profile in which a field is missing, a build dimension or the nozzle is not greater than 0, or the slot count is outside 1–16, with an error naming the file and the field, and MUST still load the other profiles.
C5: A-DOC-1 MUST store the chosen printer's id in the document; a new document in a 3D print project has none until the member chooses.
C6: A-UI-1 MUST list every loaded profile with its name, bed size and number of slots, and apply the chosen one as one undoable step.
C7: A-PROF-1 MUST read the profiles shipped with the app, then those in `printers` of the space folder, then those in `printers` of the member's profile folder, a profile with the ID of an earlier one taking its place.
V1: The two shipped profiles load with exactly these numbers, a broken one is named and skipped, and the choice survives save and open.
