---
id: UC-ELEC-04
title: Promote a breadboard and finish the board
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p9, SRC-21#p10, SRC-21#p11, SRC-21#p12, SRC-16#p31]
persona: all
serves: [F-ELEC-4, F-ELEC-2]
realizes: [F-ELEC-4.UC-1, F-ELEC-4.UC-2, F-ELEC-4.UC-3, F-ELEC-2.UC-3]
satisfies: [F-ELEC-4.AC1, F-ELEC-4.AC2, F-ELEC-4.AC3, F-ELEC-4.AC4, F-ELEC-4.AC5, F-ELEC-4.AC6, F-ELEC-4.AC7, F-ELEC-4.AC8, F-ELEC-4.AC9, F-ELEC-2.AC7, F-ELEC-2.AC8]
screens: [SCR-ELEC-01, DLG-ELEC-02, SCR-ELEC-02, SCR-ELEC-05]
flow: FL-ELEC-03
maturity: draft
hash: dbcae4ee373b
pins: [definition@0.11.2, design@0.16.15]
---

G1: Turn a working breadboard into a board that can be milled.
P1: The project has a breadboard layout.
T1: The member clicks Promote ▸ Milled board in SCR-ELEC-01.
S1: In DLG-ELEC-02 the member picks the 70 × 50 mm blank, keeps Single-sided and Fewest jumpers, and clicks Promote.
S2: The board opens in SCR-ELEC-02 with the parts arranged as on the breadboard; auto layout runs.
S3: The member reads the result card: 9 of 10 routed, and 5V has to cross D2.
S4: The member drags S1; its traces follow, and a clash with A0 is hatched red with a fix chip beside it.
S5: The member clicks Move S1 back on the chip.
S6: The member selects the 5V airwire and presses J; a jumper with two pads completes the board.
S7: The design check passes.
X1: S1 — the parts do not fit the blank → the dialog gives the smallest size that fits.
X2: S2 — auto layout is not available yet, or was stopped → the connections are airwires, and the member routes them with Assist.
X3: S3 — the member does not like the result → Try again or Smaller board.
X4: S5 — the member prefers another fix → more ▾ offers Re-route these two and Make a jumper.
X5: S6 — the member later wants copper again → Make trace puts the trace back if there is a path.
O1: A milled board with all 10 connections and one jumper is in the project; the breadboard is unchanged.
