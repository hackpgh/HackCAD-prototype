---
id: UXR-SKETCH-004
title: Plain names for sketch items and rules
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-3, F-SKT-4, F-SKT-5]
applies_to: [SCR-SKETCH-01, SCR-SKETCH-02, DLG-SKETCH-03]
source: [SRC-15#p40, SRC-18#p7, SRC-18#p8, SRC-18#p9]
maturity: draft
hash: 875657fdc0c6
pins: [definition@0.10.2, design@0.15.11]
---

C1: Text about a sketch MUST name items as a person sees them ("Top edge", "Left circle", "Corners A"), never by an internal number.
C2: Constraint names MUST be those of the reference guide: Coincident, Horizontal, Vertical, Parallel, Perpendicular, Tangent, Equal, Symmetric, Midpoint, Concentric, Collinear, On curve, Lock, Construction.
C3: Text MUST say "rule" or "size" to a member, and MUST NOT say "over-constrained", "degrees of freedom" or "solver".
V1: A search of the sketch strings finds none of the three banned terms, and every rule row is a sentence.
