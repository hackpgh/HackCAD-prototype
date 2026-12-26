---
id: UC-EXPORT-03
title: Send a multicolour print to the slicer
status: active
version: 0.17.0
rev: 1
maturity: draft
area: EXPORT
serves: [F-XCH-2]
realizes: [F-XCH-2.UC-1]
satisfies: [F-XCH-2.AC1, F-XCH-2.AC2, F-XCH-2.AC3, F-XCH-2.AC4]
persona: [all]
screens: [DLG-EXPORT-01]
flow: FL-EXPORT-01
source: [SRC-19#p24, SRC-24#p24, SRC-16#p21]
hash: 7d462fc308ae
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-EXPORT-01]
---

G1: Slice without setting colours or plates again.
P1: Bodies have filament slots and lie on plates.
T1: The member clicks "Export 3MF" in the Print workspace.
S1: DLG-EXPORT-01 opens with "3MF" chosen and "Open with" set to the printer's slicer.
S2: The member clicks "Save and open".
S3: The slicer opens with the same plates, colours and slots.
X1: S2 — the slicer is not found → the file is saved, and the member chooses the program or opens it by hand
X2: S1 — a body has no slot of its own while others have one → it uses slot 1 and the sheet says so before the export (DLG-EXPORT-01 S10); a body in slot 1 counts as one without a slot of its own
O1: One .3mf file beside the project, open in the slicer; for PrusaSlicer one file per plate.
