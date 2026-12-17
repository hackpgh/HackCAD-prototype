---
id: UC-WOOD-03
title: Design a turned leg and print its template
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-5]
realizes: [F-WOOD-5.UC-1, F-WOOD-5.UC-2]
satisfies: [F-WOOD-5.AC1, F-WOOD-5.AC2, F-WOOD-5.AC3, F-WOOD-5.AC4]
screens: [SCR-WOOD-06, DLG-WOOD-02]
source: [SRC-26#p6, SRC-26#p7, SRC-26#p8]
hash: 43b526d70d50
pins: [definition@0.3.0, design@0.4.8]
---

G1: Draw a leg in diameters, and take it to the lathe at full size.
P1: A square blank stands in the model.
T1: The member clicks the blank's face ▸ Sketch ▸ Turning profile.
S1: On SCR-WOOD-06 the member draws half the outline beside the centre line; the ghost shows the rest.
S2: The member adds diameters and stations.
S3: The member types 5 in Keep square above and clicks Revolve leg.
S4: The member opens DLG-WOOD-02 and clicks Print.
S5: The member reads the reminder, continues, and chooses Actual size in the print window.
X1: S2 — a diameter is larger than the blank → it turns red with the blank's size
X2: S5 — the printed square does not measure 1 in → the member prints again at actual size
O1: A leg in the model, and a paper template with stations.
<!-- file: prose.md -->
The check square is the only proof that the paper is right, so it is on every page.
