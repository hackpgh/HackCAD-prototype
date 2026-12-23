---
id: UXR-LIB-002
title: The insert mode is always visible
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-2]
satisfies: [F-LIB-2.AC4, F-LIB-2.AC5]
source: [SRC-15#p23, SRC-15#p51, SRC-16#p9, SRC-16#p31]
hash: 39c6e99d04e9
pins: [definition@0.2.0]
---

C1: Every inserted part MUST show its mode (Footprint, Part or Reference) as a chip on its tree row.
C2: References MUST be drawn grey and see-through with a lock icon, in every workspace.
C3: The explanation of a mode MUST say whether the part appears in the parts list and in exports.
V1: The same part inserted in the three modes can be told apart in the tree and in a greyscale screenshot.
<!-- file: prose.md -->
Members could not tell why a part was missing from the parts list. The chip answers that where they look first.
