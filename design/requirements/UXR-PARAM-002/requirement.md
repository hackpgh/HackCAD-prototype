---
id: UXR-PARAM-002
title: Values read in the project's units
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1, F-PRM-2]
applies_to: [SCR-PARAM-01, SCR-PARAM-02]
source: [SRC-16#p10, SRC-18#p5]
maturity: draft
hash: 642b7f21c39b
pins: [definition@0.12.1, design@0.17.1]
---

C1: Results MUST be shown in project units: fractions of an inch to 1/32, inches to three decimals, or millimetres, as the project type sets.
C2: A shown value that has been rounded SHOULD show its unrounded value on hover.
C3: Units MUST be shown beside a result, and MUST NOT be required when typing.
V1: In an inch project set to fractions, typing 3/4 shows 3/4 in, and hovering shows 19.05 mm.
