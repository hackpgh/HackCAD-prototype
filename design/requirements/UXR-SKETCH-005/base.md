---
id: UXR-SKETCH-005
title: Linked values light up together
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-7, F-SKT-8]
applies_to: [SCR-SKETCH-02, SCR-SKETCH-03, SCR-SKETCH-04]
source: [SRC-16#p33, SRC-18#p33, SRC-24#p4]
maturity: draft
hash: 0f4c52cb428d
pins: [definition@0.4.5, design@0.8.10]
---

C1: Hovering an = A tag, its group's dimension, its map button or its list row MUST highlight the dimension and every tag of that group.
C2: The highlight MUST appear within 100 ms and end when the pointer leaves.
V1: Hovering any = A tag on a rectangle with r_side = R8 lights the R8 dimension and all three tags.
<!-- file: prose.md -->
The 100 ms are assumed.
