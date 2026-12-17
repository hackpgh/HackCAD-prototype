---
id: UC-PRINT-01
title: Colour, lay out and check a multicolour print
status: active
version: 0.1.0
rev: 0
maturity: draft
area: PRINT
serves: [F-PRT-2, F-PRT-3]
realizes: [F-PRT-2.UC-1, F-PRT-3.UC-1, F-PRT-3.UC-2]
satisfies: [F-PRT-2.AC1, F-PRT-2.AC2, F-PRT-2.AC3, F-PRT-2.AC4, F-PRT-2.AC5, F-PRT-3.AC1, F-PRT-3.AC2, F-PRT-3.AC3, F-PRT-3.AC4, F-PRT-3.AC5]
screens: [SCR-PRINT-01, SCR-PRINT-02]
flow: FL-PRINT-01
source: [SRC-15#p9, SRC-16#p21, SRC-24#p22, SRC-24#p23]
hash: 171699abc915
pins: [definition@0.3.0, design@0.4.8]
---

G1: Turn finished bodies into plates with the right colours and as little support as possible (SRC-15#p9 UC-12).
P1: The printer is chosen and the bodies fit it.
T1: The member opens the Print tab.
S1: On SCR-PRINT-01 the member sets the material and colour of each slot in the Filaments list.
S2: The member drags a filament onto each body, and onto the raised text to give that face its own colour.
S3: The member selects a body and clicks Orient; SCR-PRINT-02 shows the candidates side by side; the member uses one.
S4: The member clicks Supports and reads where overhangs are.
S5: The member clicks Pack ▸ Auto and checks the plates.
S6: The member clicks Export 3MF.
X1: S2 — the printer has one slot → bodies are grouped by colour on separate plates and the member is told
X2: S4 — an overhang is red → the member orients the body again, or keeps it and lets the slicer add supports
X3: S5 — a body does not fit any plate → it stays off the plates, marked "too big", with Split for printing
X4: S5 — the project has variants → Pack variants uses the quantities of the variant table
O1: Plates with colours, orientations and quantities are stored in the project and go to the slicer in one file.
<!-- file: prose.md -->
This is the second half of the source's UC-12. Splitting the body, the first half, is in the model workspace's design.
