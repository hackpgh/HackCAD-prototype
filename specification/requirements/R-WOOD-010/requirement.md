---
id: R-WOOD-010
title: Panel from boards
status: active
version: pending
rev: 1
page: REQ.WOOD
slot: reqs
order: 10
source: [F-WOOD-4.C5, F-WOOD-4.AC4]
constrained_by: [A-EVAL-1, A-WOOD-1, A-UI-1, M-FEAT-1]
design: [SCR-WOOD-05.E1, SCR-WOOD-05.E2, SCR-WOOD-05.E3, SCR-WOOD-05.S1, SCR-WOOD-05.S2, SCR-WOOD-05.I2, SCR-WOOD-05.I1, SCR-WOOD-05.A1]
requires: [R-WOOD-003]
hash: 4efebf686768
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-UI-1, A-WOOD-1]
---

C1: A-EVAL-1 MUST split a panel's width into the smallest number of equal boards that are no wider than the given board width, and keep the panel one body for later features.
C2: A-EVAL-1 MUST run the grain along the panel's length and turn the growth rings of every second board over.
C3: A-EVAL-1 MUST let the member move a joint between two boards, and keep each board at least 1 in wide.
C4: A-WOOD-1 MUST list each board of the panel on the cut list with its own width.
C5: A-EVAL-1 MUST split each piece again by the same rule when the panel is split in two.
C6: A-UI-1 MUST show the ends of the boards with their rings, and the line "Alternating rings keep the top flatter".
V1: The coffee table top gets four boards, and its two halves are split again after the cut.
