---
id: SCR-HELP-04
title: Interactive tutorial
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-4]
satisfies: [F-APP-4.AC4]
over: SCR-SHELL-02
source: [SRC-16#p11, SRC-15#p2, SRC-15#p38]
hash: d495d06b9b2b
pins: [definition@0.2.0]
---

E1: Panel with the tutorial's name, progress ("4 of 10") and time left | the tutorial file | docked at the right, above the properties
E2: Step text: what to do and one line on why | the tutorial file | the step's control is ringed in the window
E3: "Show me" button | — | plays the step as a short animation over the window without doing it
E4: "Back" and "Skip step" buttons | — | "Skip step" does the step for the member
E5: "Leave tutorial" button | — | —
S1: state step done: → a check mark, and the next step appears by itself
S2: state off the path: the member did something else → "That's fine. To carry on: ‹step›" with "Undo to the last step"
S3: state finished: → "You made a phone stand" with "Export it", "Start your own" and "Try another"
S4: state returning: the tutorial was left part-way → SCR-SHELL-01 shows "Continue · 4 of 10"
I1: entry: the tutorial card on SCR-SHELL-01, or Help ▸ Tutorials
I2: leaving asks nothing; the project so far is kept as an ordinary project
I3: every tool works as usual during a tutorial; nothing is locked
A1: step text is announced when it changes; the ringed control can be focused with Ctrl/Cmd+J
<!-- file: prose.md -->
A real project built in the real window, one step at a time. It uses the member's own clicks, so what is learned carries over directly. Ctrl/Cmd+J for jumping to the ringed control is assumed.
