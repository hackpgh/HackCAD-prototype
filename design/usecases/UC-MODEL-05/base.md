---
id: UC-MODEL-05
title: Reorder or switch off a step
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-HIST-1]
realizes: [F-HIST-1.UC-2]
satisfies: [F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-1.AC7]
screens: [SCR-MODEL-02]
source: [SRC-15#p35, SRC-16#p14, SRC-18#p20]
hash: acfe4741579f
pins: [definition@0.10.1, design@0.15.4]
---

G1: Try the part without a step, or with two steps in another order.
P1: The part has at least two steps.
T1: The member right-clicks or drags a step in the History bar (SCR-MODEL-02).
S1: The member chooses Suppress; the step turns grey with a strike-through and the part is rebuilt without it.
S2: The member drags another step to a new place; a bar shows where it will land.
S3: The member releases it; the part is rebuilt in the new order.
X1: S2 — the place is before something the step depends on → the bar turns red and the hint bar says "Fillet 2 needs an edge made by Extrude 1".
X2: S1 — later steps need the suppressed step → they turn red, and the coach offers to switch it on again.
O1: The new order or the suppressed state is stored in the project and can be undone.
<!-- file: prose.md -->
Suppressing is also the way to carry on when a step cannot be repaired now.
