---
id: TC-1
title: Limits of the MK4
verifies: [C1, C2, C3]
---

GoogleTest, printer Prusa MK4 (250 × 210 × 220).

| Box (X × Y × Z) | Expected |
|---|---|
| 126 × 84 × 5 | fits |
| 250 × 210 × 220 | fits |
| 210 × 250 × 10 | fits (a quarter turn) |
| 294 × 84 × 5 | does not fit; X over by 44 |
| 100 × 100 × 240 | does not fit; Z over by 20; "fits if turned" |
| 260 × 260 × 260 | does not fit; X over by 10, Y over by 50, Z over by 40 |
