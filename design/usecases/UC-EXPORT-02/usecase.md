---
id: UC-EXPORT-02
title: Export a face or sketch for the laser or CNC
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-4]
realizes: [F-XCH-4.UC-1]
satisfies: [F-XCH-4.AC1, F-XCH-4.AC3, F-XCH-4.AC4]
persona: [all]
screens: [DLG-EXPORT-01, DLG-EXPORT-02]
flow: FL-EXPORT-02
source: [SRC-15#p9, SRC-16#p19, SRC-23#p17]
hash: f1243afc923f
pins: [definition@0.11.2, design@0.16.15]
---

G1: Get a true-size file with closed outlines and with cuts and engraving kept apart.
P1: The project has a flat panel or a sketch.
T1: The member selects the panel's face and presses Ctrl/Cmd+E.
S1: The member chooses "DXF" in DLG-EXPORT-01; DLG-EXPORT-02 opens with the profile "HackPGH laser".
S2: The member checks that the outline is "Cut" and the labels are "Engrave".
S3: The member reads "6 closed · 0 open" and, if needed, sets the kerf.
S4: The member clicks "Export".
X1: S3 — a loop is open → the gap is shown; "Join" closes it
X2: S3 — a slot is narrower than the kerf → it is marked and the member changes the kerf or the slot
O1: One file at true size, with each operation on its own layer or in its own colour.
