---
id: UC-LIB-05
title: Use a router base or measure a plate
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
persona: all
serves: [F-LIB-1]
realizes: [F-LIB-1.UC-2]
satisfies: [F-LIB-1.AC4, F-LIB-1.AC5]
screens: [SCR-LIB-01, DLG-LIB-03]
source: [SRC-18#p34, SRC-20#p11]
hash: 96d9d0e3b1e9
pins: [definition@0.3.0, design@0.4.8]
---

G1: The right holes for a router.
P1: A table top is being modelled.
T1: The member opens the Hardware shelf ▸ Router bases.
S1: The member picks the model; its hole pattern and plate size are shown (SCR-LIB-01).
S2: The member uses the pattern in the Hole tool or inserts the plate as a footprint.
X1: S1 — the model is not listed → "Measure from my plate" opens DLG-LIB-03.
O1: The holes match the base; a measured plate is kept in My library.
<!-- file: prose.md -->
Choosing the model is the normal way; measuring is the fallback.
