---
id: UC-WOOD-02
title: Cabinet with drawers, and a wide top
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-4]
realizes: [F-WOOD-4.UC-1, F-WOOD-4.UC-2, F-WOOD-4.UC-3]
satisfies: [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC4, F-WOOD-4.AC5]
screens: [DLG-WOOD-01, SCR-WOOD-05]
source: [SRC-23#p6, SRC-23#p7, SRC-26#p11]
hash: 8b60c17dc0b1
pins: [definition@0.3.0, design@0.4.8]
---

G1: Get all panels of a cabinet, its drawers or a glued top from a few sizes.
P1: The project has a sheet stock, and a lumber stock for the top.
T1: The member clicks Cabinet.
S1: In DLG-WOOD-01 the member types width, depth and height, and clicks OK.
S2: The member hovers the panel list and sees each panel light up.
S3: The member clicks the front opening, then Drawers; sets 3, Graduated and the slides.
S4: The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards about 5 1/2 in.
X1: S1 — a panel must differ → Edit panel changes only that one
X2: S3 — the slides are too long → the next shorter one is offered
O1: Panels, boxes, fronts and boards, each a part with its stock, follow the sizes given.
<!-- file: prose.md -->
The cabinet comes from the mill stand tutorial, the top from the coffee table.
