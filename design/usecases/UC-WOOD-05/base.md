---
id: UC-WOOD-05
title: Cut list, shopping and plans
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-1, F-WOOD-2, F-WOOD-7]
realizes: [F-WOOD-1.UC-2, F-WOOD-7.UC-1, F-WOOD-7.UC-2, F-WOOD-7.UC-3]
satisfies: [F-WOOD-1.AC4, F-WOOD-2.AC3, F-WOOD-2.AC5, F-WOOD-7.AC1, F-WOOD-7.AC2, F-WOOD-7.AC3, F-WOOD-7.AC4, F-WOOD-7.AC5, F-WOOD-7.AC6]
screens: [SCR-WOOD-01, SCR-WOOD-08, DLG-WOOD-03]
source: [SRC-15#p9, SRC-23#p18, SRC-26#p4, SRC-26#p17, SRC-26#p18]
hash: 85af4a37addf
pins: [definition@0.3.0, design@0.4.8]
---

G1: Leave for the lumber yard and the shop with the right papers (SRC-15#p9 UC-11, second half).
P1: The parts are cut from stock.
T1: The member clicks Cut list.
S1: On SCR-WOOD-01, earlier, the member set Mill to for rough boards.
S2: On SCR-WOOD-08 the member checks the list and turns on Rough sizes.
S3: The member opens Lumber order and picks the grade.
S4: The member opens Sheet layout and checks kerf and grain.
S5: The member opens DLG-WOOD-03, looks over the sheets and exports the PDF.
X1: S2 — a part has no stock → its row is amber; the member picks one
X2: S4 — a part does not fit a sheet → it is listed in red with its size
O1: A cut list, an order, sheet layouts and plans that match the model.
<!-- file: prose.md -->
Nothing here is typed twice: every number comes from the parts.
