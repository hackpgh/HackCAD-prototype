---
id: UC-WOOD-06
title: One project, several shops
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-FAB-1]
realizes: [F-FAB-1.UC-1, F-FAB-1.UC-2]
satisfies: [F-FAB-1.AC1, F-FAB-1.AC2, F-FAB-1.AC3, F-FAB-1.AC4]
screens: [SCR-WOOD-09]
source: [SRC-23#p9, SRC-23#p17]
hash: 2f0d904a6615
pins: [definition@0.3.0, design@0.4.8]
---

G1: Send each part to the machine that makes it.
P1: The project has bodies made in different ways.
T1: The member clicks the chip of a body.
S1: On SCR-WOOD-09 the member chooses laser for the acrylic face.
S2: The member filters the tree by print to check nothing is missing.
S3: The member clicks Export ▸ By process and reads the groups.
S4: The member clicks Export all.
X1: S3 — a body is in the wrong group → clicking it selects it, and its chip can be changed there
X2: S4 — a group cannot be written → the others are, and the message names the group and the reason
O1: A folder with one folder per process.
<!-- file: prose.md -->
The mill, marked ref, is in no group. That is how the member knows the label works.
