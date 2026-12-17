---
id: R-ELEC-042
title: Layout result card and connection counts
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 42
source: [F-ELEC-4.C6, F-ELEC-4.C9, F-ELEC-4.AC3, F-ELEC-4.AC5, F-ELEC-4.AC9, SRC-15#p33, SRC-21#p10, SRC-21#p16]
requires: [R-ELEC-041]
constrained_by: [A-UI-1, A-ELEC-1]
design: [SCR-ELEC-02.E19, SCR-ELEC-05.E1, SCR-ELEC-05.E2, SCR-ELEC-05.E3, SCR-ELEC-05.E4, SCR-ELEC-05.E5, SCR-ELEC-05.E6, SCR-ELEC-05.S2, SCR-ELEC-05.S3, SCR-ELEC-05.I2, SCR-ELEC-05.I3, SCR-ELEC-05.A1, UXR-ELEC-003]
hash: 72dc04f28c3d
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST show after every auto layout a card with the connections made and their total, the number of jumpers, the board size and the result of the design check.
C2: A-UI-1 MUST list each open connection with the net it would have to cross, and highlight both on the board while the pointer is on the row.
C3: A-UI-1 MUST offer Make jumper per open connection and Add jumpers for the rest, showing the proposed jumper as a ghost before it is added.
C4: A-UI-1 MUST offer Try again and Smaller board, each as one undo step.
C5: A-ELEC-1 MUST supply one count of connections made and in total, and the card, the tree row ("Connections 9 / 10"), the status bar and the design check show that same count.
C6: A-UI-1 MUST list trace segments in the tree only when the Connections row is expanded.
C7: A-UI-1 MUST show in the status block the number of free parts when at least one part is locked or constrained, and 0 otherwise.
V1: After laying out the night light with one open connection, the card, the tree and the status bar all give 9 of 10.
