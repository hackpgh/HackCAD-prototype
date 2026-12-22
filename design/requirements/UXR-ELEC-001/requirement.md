---
id: UXR-ELEC-001
title: One selection in every view
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p8, SRC-28#p12]
serves: [F-ELEC-3]
satisfies: [F-ELEC-3.AC6]
applies_to: [SCR-ELEC-01, SCR-ELEC-02, SCR-ELEC-03]
maturity: draft
hash: 6970fcd0b9e9
pins: [definition@0.11.2, design@0.16.15]
---

C1: Selecting a part, net or connection in one electronics view MUST highlight it in every other open view and in the model tree.
C2: A selection that a view does not contain MUST be shown as missing in that view's panel ("R1 is not on this board") rather than ignored.
V1: With the board and schematic side by side, a click on R1 in either shows it highlighted in both and in the tree.
