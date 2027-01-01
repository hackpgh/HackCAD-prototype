---
id: R-ELEC-012
title: Route assist
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 12
source: [F-ELEC-2.C4, F-ELEC-2.AC4, SRC-15#p28, SRC-19#p10]
requires: [R-ELEC-010]
constrained_by: [A-ELEC-2, A-UI-1]
design: [SCR-ELEC-02.E7, SCR-ELEC-02.S4, SCR-ELEC-02.I5, UXR-ELEC-003]
hash: 0e8b37d72ed1
pins: [specification@0.21.4]
refs: [A-ELEC-2, A-UI-1]
---

C1: A-ELEC-2 MUST route every open connection of one chosen net on the board's copper layers at the board's rules, on a grid of 0.1 mm or finer.
C2: A-ELEC-2 MUST push unlocked traces of other nets aside where that makes room, keeping them connected and within the rules.
C3: A-ELEC-2 MUST NOT move parts, pads, vias placed by hand or locked traces.
C4: A-ELEC-2 MUST use vias only on two-layer boards and prefer a path without them when it is at most 1.5 times as long.
C5: A-ELEC-2 MUST leave the board unchanged and return the nets in the way when it cannot route a connection of the chosen net; a connection to a part that is not on the board yet is left open and named, and does not stop the others.
C6: A-ELEC-2 MUST return the same result for the same board and the same net.
C7: A-ELEC-2 MUST finish one net of a 220 × 88 mm two-layer board with 22 connections within 1 s, and stop within 100 ms when cancelled.
C8: A-UI-1 MUST add the result as one undo step with unlocked traces, or name the nets in the way and offer what can help: unlocking the traces in the way, or a second copper layer (Make jumper is not built yet, #129).
V1: Assisting a net between two traces 1.2 mm apart pushes them apart and leaves 0 design errors.
