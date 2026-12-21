---
id: UC-ELEC-08
title: Keep a case in step with KiCad
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p5]
persona: all
serves: [F-ELEC-1]
realizes: [F-ELEC-1.UC-2, F-ELEC-1.UC-3]
satisfies: [F-ELEC-1.AC3, F-ELEC-1.AC4, F-ELEC-1.AC6, F-ELEC-1.AC7]
screens: [SCR-ELEC-04, SCR-ELEC-02]
maturity: draft
hash: decf5304b420
pins: [definition@0.3.0, design@0.4.8]
---

G1: Get a new board revision into the project without redoing the case.
P1: The project has a linked board.
T1: The member saves the board in KiCad.
S1: HackCAD reloads the board, and the banner in SCR-ELEC-04 says what changed.
S2: The member clicks Show changes and looks at the moved parts.
S3: The member checks the case, whose openings have moved with the connectors.
X1: S1 — the file was moved or deleted → the last version stays, and the banner offers Locate file.
X2: S1 — the file is half written or damaged → the last good version stays, and the reload is tried again.
X3: S3 — a connector was removed in KiCad → its opening turns red in History and is named in the banner.
X4: S2 — the member wants to change the board here → Make a copy creates an editable board that no longer follows KiCad.
O1: The board and the case match the KiCad file.
<!-- file: prose.md -->
This use case is step 2b of the handheld tutorial.
