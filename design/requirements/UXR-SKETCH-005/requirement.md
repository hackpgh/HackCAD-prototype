---
id: UXR-SKETCH-005
title: Linked values light up together
status: active
version: 0.8.16
rev: 1
area: SKETCH
serves: [F-SKT-7, F-SKT-8]
applies_to: [SCR-SKETCH-02, SCR-SKETCH-03, SCR-SKETCH-04]
source: [SRC-16#p33, SRC-18#p33, SRC-24#p4]
maturity: draft
hash: c22f4c206a9e
pins: [definition@0.11.1, design@0.16.7]
---

C1: Hovering an = A tag, its group's dimension, its map button or its list row MUST highlight the dimension and every tag of that group.
C2: The highlight MUST appear within 100 ms and end when the pointer leaves.
V1: Hovering any = A tag on a rectangle with r_side = R8 lights the R8 dimension and all three tags.
