---
id: UC-CAM-03
title: Mill a circuit board
status: active
version: 0.16.7
rev: 1
maturity: draft
area: CAM
persona: [all]
serves: [F-CAM-8, F-CAM-6 (S3)]
realizes: [F-CAM-8.UC-1, F-CAM-8.UC-2, F-CAM-8.UC-3, F-CAM-6.UC-2]
satisfies: [F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.AC3, F-CAM-8.AC4, F-CAM-8.AC5, F-CAM-6.AC5]
screens: [SCR-CAM-05, DLG-CAM-06, SCR-CAM-03, DLG-CAM-03]
flow: FL-CAM-05
source: [SRC-15#p10, SRC-16#p26, SRC-19#p25, SRC-21#p14]
hash: 79e0e6ee537f
pins: [definition@0.11.1, design@0.16.6]
refs: [DLG-CAM-03, DLG-CAM-06, SCR-CAM-03, SCR-CAM-05, UC-18]
---

G1: Go from a board to a checked board-milling job (SRC-15's UC-18).
P1: A board designed in HackCAD exists, or copper, hole and outline layers as SVG or DXF.
T1: The member clicks Mill this board on the board, or Import copper layers in the CAM workspace.
S1: CAM opens with the space's desktop CNC and copper-clad stock chosen (SCR-CAM-05).
S2: The member reviews the operations: isolation, one drill pass per hole size, and the outline last; a double-sided board also has the flip with pins.
S3: The member turns on Height map and probes or touches off the grid points (DLG-CAM-06).
S4: The member simulates each side (SCR-CAM-03) and posts (DLG-CAM-03).
X1: S2 — a gap is narrower than the bit's cut → it is marked on the board, with Use a finer bit and Go to the board.
X2: S2 — two nets touch → the job says which, and it cannot be posted until the board is fixed.
X3: S3 — the machine has no probe → the manual Z-touch steps are shown instead.
X4: S4 — the machine profile is not complete → posting lists what is missing and opens the machine setup.
X5: S1 — an imported layer has an open outline → the layer is named and the gap is marked.
O1: A job linked to the board is stored, with one file per side on a machine that changes bits during a job.
