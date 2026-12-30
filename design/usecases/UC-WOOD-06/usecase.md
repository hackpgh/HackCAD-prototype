---
id: UC-WOOD-06
title: One project, several shops
status: active
version: 0.17.3
rev: 4
maturity: draft
area: WOOD
persona: all
serves: [F-FAB-1]
realizes: [F-FAB-1.UC-1, F-FAB-1.UC-2]
satisfies: [F-FAB-1.AC1, F-FAB-1.AC2, F-FAB-1.AC3, F-FAB-1.AC4, F-FAB-1.AC5]
screens: [SCR-WOOD-09]
flow: FL-WOOD-06
source: [SRC-23#p9, SRC-23#p17]
hash: 071fa6573dc5
pins: [definition@0.12.4, design@0.17.4]
refs: [SCR-WOOD-09]
---

G1: Send each part to the machine that makes it.
P1: The project has bodies made in different ways; each got a process when it was made, from the project type, the library entry or the body it came from.
T1: The member clicks the chip of a body.
S1: On SCR-WOOD-09 the member chooses laser for the acrylic face.
S2: The member filters the tree by print to check nothing is missing.
S3: The member clicks File ▸ Export by process and reads the groups.
S4: The member clicks Export all.
X1: S3 — a body is in the wrong group → clicking its row selects it, and its chip can be changed there
X2: S4 — a group cannot be written → the others are, and the message names the group and the reason
O1: A folder with one folder per process.
