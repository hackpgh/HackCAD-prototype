---
id: UC-SHELL-09
title: Undo an experiment
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-2]
realizes: [F-APP-2.UC-1]
satisfies: [F-APP-2.AC1]
persona: [all]
screens: [SCR-SHELL-02, SCR-SHELL-04]
flow: FL-SHELL-01
source: [SRC-15#p18, SRC-16#p6]
hash: 97336d6aa428
pins: [definition@0.12.1, design@0.17.1]
---

G1: Try an idea and return to how things were.
P1: The project has several changes, some made in a sketch and some on the model.
T1: The member does not like the result.
S1: The member presses Ctrl/Cmd+Z; the last change is undone in SCR-SHELL-02, and the Edit menu names the next one ("Undo Fillet 2").
S2: The member keeps pressing until the model is right, including back into sketch changes.
S3: The member presses Shift+Ctrl/Cmd+Z to bring a change back.
X1: S3 — the member made a new change after undoing → there is nothing to redo and the command is grey
O1: The project is at the chosen state, and the status bar shows whether it differs from the saved file.
