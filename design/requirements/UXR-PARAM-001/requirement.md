---
id: UXR-PARAM-001
title: Every number field is the same field
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1]
applies_to: [SCR-PARAM-02, SCR-SKETCH-03, SCR-SKETCH-04]
source: [SRC-15#p39, SRC-16#p6, SRC-16#p10, SRC-18#p5]
maturity: draft
hash: 35c45c2d7bc0
pins: [definition@0.5.1, design@0.10.8]
---

C1: Every field that takes a number, in every workspace, MUST accept units, formulas and parameter names as SCR-PARAM-02 describes.
C2: A value that comes from a parameter MUST always be shown with its name and its number together.
C3: Text typed in a field MUST be kept when it is refused, so that the member corrects it instead of typing it again.
V1: The same formula, =wall * 2, is accepted in a sketch dimension, an extrude distance, a fillet radius and a pattern spacing.
