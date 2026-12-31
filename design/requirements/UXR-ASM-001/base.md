---
id: UXR-ASM-001
title: Placed, partly placed and free look different without colour
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
serves: [F-ASM-4]
satisfies: [F-ASM-4.AC3]
applies_to: [SCR-ASM-01, SCR-ASM-04]
source: [SRC-28#p19, SRC-16#p9]
hash: 4af2b1ecb0ef
pins: [definition@0.12.4, design@0.17.4]
---

C1: Placed parts MUST be drawn solid; partly placed parts MUST show an arrow for each direction still free; free parts MUST have a dashed outline and a "free" tag.
C2: The three states MUST be distinguishable in a black-and-white screenshot.
V1: Convert a screenshot with all three states to grayscale and name the state of each part.
<!-- file: prose.md -->
The colours follow the UX design: solid ink, blue arrows, and blue dashes.
