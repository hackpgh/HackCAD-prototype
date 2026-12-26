---
id: UXR-LIB-002
title: The insert mode is always visible
status: active
version: 0.17.0
rev: 1
area: LIB
maturity: draft
serves: [F-LIB-2]
satisfies: [F-LIB-2.AC4, F-LIB-2.AC5]
source: [SRC-15#p23, SRC-15#p51, SRC-16#p9, SRC-16#p31]
hash: 269699246811
pins: [definition@0.12.1, design@0.17.1]
---

C1: Every inserted part MUST show its mode (Footprint, Part or Reference) on its tree row, after its name.
C2: References MUST be drawn grey and see-through with a lock icon, in every workspace.
C3: The explanation of a mode MUST say whether the part appears in the parts list and in exports.
V1: The same part inserted in the three modes can be told apart in the tree and in a greyscale screenshot.
