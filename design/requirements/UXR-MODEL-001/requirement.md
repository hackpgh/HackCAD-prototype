---
id: UXR-MODEL-001
title: Every tool works the same way
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-2, F-FEAT-1, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-6, F-FEAT-7, F-FEAT-9, F-FEAT-11, F-FEAT-12]
satisfies: [F-FEAT-2.AC5]
source: [SRC-16#p5, SRC-16#p6]
hash: 69efd52e705a
pins: [definition@0.11.2, design@0.16.15]
---

C1: Every solid tool MUST follow select, preview, commit: a ghost on the first valid input, Enter or OK to commit, Esc to cancel.
C2: A tool started without a fitting selection MUST ask for the pick in the hint bar and MUST NOT open an empty dialog.
C3: OK and Cancel MUST be in the same place in every tool's panel, and clicking empty space MUST NOT commit.
C4: Every number field MUST accept a number, a unit, an expression and =name.
V1: The same scripted sequence (start without a selection, pick, type, Esc; then again with Enter) passes for every tool of the Model toolbar.
