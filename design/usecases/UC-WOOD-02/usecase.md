---
id: UC-WOOD-02
title: Cabinet with drawers, and a wide top
status: active
version: 0.17.3
rev: 3
maturity: draft
area: WOOD
persona: all
serves: [F-WOOD-4]
realizes: [F-WOOD-4.UC-1, F-WOOD-4.UC-2, F-WOOD-4.UC-3]
satisfies: [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC4, F-WOOD-4.AC5, F-WOOD-4.AC6]
screens: [DLG-WOOD-01, SCR-WOOD-05]
flow: FL-WOOD-02
source: [SRC-23#p6, SRC-23#p7, SRC-26#p11]
hash: 5997948961d2
pins: [definition@0.12.3]
refs: [DLG-WOOD-01, SCR-WOOD-05]
---

G1: Get all panels of a cabinet, its drawers or a glued top from a few sizes.
P1: The project has a sheet stock, and a lumber stock for the top.
T1: The member clicks Cabinet.
S1: In DLG-WOOD-01 the member types width, depth and height, and clicks OK.
S2: The member hovers the panel list and sees each panel light up.
S3: With the cabinet selected the member clicks Add drawers (DLG-WOOD-01); sets 3, Graduated and the slides.
S4: The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards about 5 1/2 in.
X1: S1 — a panel must differ → Edit panel changes only that one
X2: S3 — the slides are too long → the next shorter one is offered
X3: S1 — the size leaves no room inside → it is refused with the smallest size that works, and the member types another
O1: Panels, boxes, fronts and boards, each a part with its stock, follow the sizes given.
