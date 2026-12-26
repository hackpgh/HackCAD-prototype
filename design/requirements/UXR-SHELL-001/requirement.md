---
id: UXR-SHELL-001
title: One cycle for every tool
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-3, F-APP-2]
satisfies: [F-TYPE-3.AC4]
source: [SRC-16#p1, SRC-16#p5, SRC-16#p6, SRC-15#p35]
hash: 7e6d30345b74
pins: [definition@0.12.1, design@0.17.1]
---

C1: Every tool MUST follow select, preview, commit, with "OK" and "Cancel" in the same place in the properties panel.
C2: A tool chosen with nothing selected MUST ask for the pick in the hint bar, not open an empty dialog.
C3: A dashed, translucent preview MUST appear at the first input and follow every drag and keystroke.
C4: Every drag MUST show its value beside the pointer; typing replaces it, Tab moves to the next field, and units and expressions are accepted.
C5: Enter or "OK" MUST commit; Esc MUST cancel the tool, and a second Esc MUST clear the selection; a click on empty space MUST NOT commit.
C6: Invalid input MUST turn the preview red with a one-line reason and MUST NOT open a dialog.
V1: Each tool's acceptance script runs the cycle: no selection, preview, invalid value, Esc, then commit.
