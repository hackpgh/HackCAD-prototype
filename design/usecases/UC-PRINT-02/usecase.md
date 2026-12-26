---
id: UC-PRINT-02
title: Choose a printer and keep the part on its bed
status: active
version: 0.16.7
rev: 2
maturity: draft
area: PRINT
persona: all
serves: [F-PRT-1]
realizes: [F-PRT-1.UC-1, F-PRT-1.UC-2]
satisfies: [F-PRT-1.AC1, F-PRT-1.AC2, F-PRT-1.AC3, F-PRT-1.AC4, F-PRT-1.AC5]
screens: [DLG-PRINT-01, SCR-PRINT-01]
flow: FL-PRINT-02
source: [SRC-25#p6, SRC-27#p23]
hash: c5ecace9e09d
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-PRINT-01, SCR-PRINT-01]
---

G1: Have the real printer's limits and gaps apply while designing.
P1: A project is open.
T1: The member starts a 3D print project, or clicks the printer chip.
S1: In DLG-PRINT-01 the member picks the Prusa MK4 and clicks Use this printer.
S2: The member goes on modelling; the status bar line of SCR-PRINT-01 (E6) is shown in the Model tab too.
S3: The member makes the plate one cell larger; the line changes as the plate grows.
X1: S1 — the gaps of this printer were measured with a test print → the member clicks Edit clearances and saves them to their printers
X2: S3 — the body becomes too big → the line turns red with the excess and offers Split for printing
O1: The project records the printer; fits and checks use it.
