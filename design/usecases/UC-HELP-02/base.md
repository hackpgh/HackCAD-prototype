---
id: UC-HELP-02
title: Build a first part in the tutorial
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-4]
realizes: [F-APP-4.UC-3]
satisfies: [F-APP-4.AC4, F-APP-4.AC5]
persona: [all]
screens: [SCR-SHELL-01, SCR-HELP-04]
flow: FL-HELP-02
source: [SRC-15#p2, SRC-16#p11]
hash: 3aa2f66074d8
pins: [definition@0.12.1, design@0.17.1]
---

G1: Build a real part in about 10 minutes without any experience.
P1: HackCAD is open on the start screen.
T1: The member clicks the "10-minute tutorial" card.
S1: On SCR-SHELL-01 the member selects "3D print" and clicks the card "Phone stand".
S2: SCR-HELP-04 shows the first step and rings the control to use.
S3: The member does the step; it ticks and the next one appears.
S4: After the last step the member clicks "Export it" or "Start your own".
X1: S3 — the member does not understand → "Show me" plays the step
X2: S3 — the member does something else → the panel offers to undo to the last step
X3: S3 — the member leaves → the project is kept and the start screen offers to continue
O1: A finished part that the member made, saved as an ordinary project.
<!-- file: prose.md -->
There is one tutorial for each project type: phone stand, shelf, ESP32 case and drilled bracket.
