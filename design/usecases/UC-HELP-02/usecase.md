---
id: UC-HELP-02
title: Build a first part in the tutorial
status: active
version: pending
rev: 1
maturity: draft
area: HELP
serves: [F-APP-4]
realizes: [F-APP-4.UC-3]
satisfies: [F-APP-4.AC4, F-APP-4.AC5]
persona: [all]
screens: [SCR-SHELL-01, SCR-HELP-04]
flow: FL-HELP-02
source: [SRC-15#p2, SRC-16#p11]
hash: 194e9a564c3f
pins: [definition@0.12.4]
refs: [SCR-HELP-04, SCR-SHELL-01]
---

G1: Build a real part in about 10 minutes without any experience.
P1: HackCAD is open on the start screen.
T1: The member clicks the "10-minute tutorial" card.
S1: On SCR-SHELL-01 the member selects "3D print" and clicks "Start" on the tutorial card, which says "Make a phone stand".
S2: SCR-HELP-04 shows the first step and rings the control to use.
S3: The member does the step; it ticks and the next one appears.
S4: After the last step the member clicks "Export it" or "Start your own".
X1: S3 — the member does not understand → "Show me" plays the step
X2: S3 — the member does something else → the panel offers to undo to the last step
X3: S3 — the member leaves → the project is kept and the start screen offers to continue
O1: A finished part that the member made, saved as an ordinary project.
