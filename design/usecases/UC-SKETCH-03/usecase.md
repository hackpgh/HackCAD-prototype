---
id: UC-SKETCH-03
title: Settle a clash between two rules
status: active
version: 0.8.11
rev: 1
area: SKETCH
serves: [F-SKT-5]
realizes: [F-SKT-5.UC-1]
satisfies: [F-SKT-5.AC1, F-SKT-5.AC2, F-SKT-5.AC4]
persona: all
screens: [SCR-SKETCH-01, DLG-SKETCH-03]
flow: FL-SKETCH-02
source: [SRC-15#p40, SRC-18#p7]
maturity: draft
hash: f566b060558e
pins: [definition@0.10.2, design@0.15.11]
refs: [DLG-SKETCH-03]
---

G1: Understand which rules disagree and choose which one wins.
P1: A sketch is open whose two halves are each dimensioned 30.
T1: The member dimensions the whole width and types 50.
S1: The dimensions involved turn red with a warning triangle and the conflict card opens: "Width is 50, but the two halves are 30 + 30 = 60" (DLG-SKETCH-03).
S2: Hover a choice. The viewport previews what it would leave.
S3: Click Keep new, Keep old or Make it a reference.
X1: S3 — Esc or a click on the card's close button → the same as Keep old.
X2: S3 — the member continues with another tool → the card stays and the new rule stays pending.
X3: S1 — the sketch is large and the clash is one of the few that take over half a second to look into → the window waits and the card opens when the ways out are known; nothing in the sketch moves meanwhile.
O1: The sketch holds the chosen rules. One undo returns to the state before the choice.
