---
id: UXR-ASM-001
title: Placed, partly placed and free look different without colour
status: active
version: pending
rev: 1
maturity: draft
area: ASM
serves: [F-ASM-4]
satisfies: [F-ASM-4.AC3]
applies_to: [SCR-ASM-01, SCR-ASM-04]
source: [SRC-28#p19, SRC-16#p9]
hash: e88997dadc09
pins: [definition@0.12.4]
---

C1: Placed parts MUST be drawn solid; partly placed parts MUST show an arrow for each direction still free; free parts MUST have a dashed outline and a "free" tag, in the shaded displays; without shading the tag alone marks them.
C2: The three states MUST be distinguishable in a black-and-white screenshot.
C3: The marks MUST be shown while the Position panel is open or the open assembly has a positioning constraint, and MUST be left out while parts are drawn apart by Explode.
V1: Convert a screenshot with all three states to grayscale and name the state of each part.
