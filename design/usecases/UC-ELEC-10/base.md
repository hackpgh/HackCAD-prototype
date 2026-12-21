---
id: UC-ELEC-10
title: Build the board at the bench
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p13, SRC-28#p11]
persona: all
serves: [F-ELEC-8]
realizes: [F-ELEC-8.UC-1]
satisfies: [F-ELEC-8.AC1, F-ELEC-8.AC2, F-ELEC-8.AC3, F-ELEC-8.AC4, F-ELEC-8.AC5]
screens: [SCR-ELEC-08]
maturity: draft
hash: 7f06064cb496
pins: [definition@0.3.0, design@0.4.8]
---

G1: Solder every part in the right place without the computer.
P1: The project has a finished board or proto-board layout.
T1: The member clicks Build sheet.
S1: The member checks the top view and the mirrored underside in SCR-ELEC-08.
S2: The member checks that the listed jumper lengths are in stock.
S3: The member clicks Print at 1:1, and measures the 50 mm line on the paper.
S4: The member lays the board on the paper and solders in the printed order: J1, U1, R1, R2, D1, S1, LDR1.
X1: S1 — connections are still open → the sheet says how many.
X2: S3 — the line is not 50 mm → the printer scaled the page; the member prints again at 100%.
O1: A soldered board.
<!-- file: prose.md -->
This use case is step 11 of the night light tutorial.
