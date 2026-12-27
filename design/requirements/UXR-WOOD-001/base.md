---
id: UXR-WOOD-001
title: Shop words, true sizes
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-1, F-WOOD-2, F-WOOD-7]
satisfies: [F-WOOD-1.AC1, F-WOOD-7.AC5]
applies_to: [SCR-WOOD-01, SCR-WOOD-02, SCR-WOOD-08, DLG-WOOD-01]
source: [SRC-16#p10, SRC-16#p32]
hash: ec47a473a3d9
pins: [definition@0.3.0, design@0.4.8]
---

C1: Lengths in woodworking projects MUST be shown as fractions to the nearest 1/32 in, with the exact decimal on hover.
C2: Every stock MUST be shown with its name and its true thickness together.
C3: A workshop term that is also a setting, such as kerf, grain, dado or FAS, MUST have a one-line explanation on hover.
V1: A walk through the listed screens finds no nominal size without its true size and no listed term without its line.
<!-- file: prose.md -->
Members speak in nominal sizes and cut in true ones. The screen must always show which is which.
