---
id: SCR-HELP-04
title: Interactive tutorial
status: active
version: pending
rev: 3
maturity: draft
area: HELP
serves: [F-APP-4]
satisfies: [F-APP-4.AC4]
over: SCR-SHELL-02
source: [SRC-16#p11, SRC-15#p2, SRC-15#p38]
hash: f1fa069cb3ce
pins: [definition@0.12.4]
refs: [SCR-SHELL-01]
---

E1: Panel with the tutorial's name, progress ("2 of 8", a bar) and time left ("9 min left") | the tutorial file | docked at the right, above the properties; over the view while the right side is folded away
E2: Step text: what the step makes, the one action to do now ("→ Press Finish sketch.") and one line on why ("Why: …") | the tutorial file | the action changes as the member goes on; its control has a ring and an arrow in the window, in a dialog too; the arrow keeps off this panel, unless the control is in it
E3: "Show me" button | — | a drawn hand shows over the window where to click and what to type for the action, without doing it
E4: "Back" and "Skip step" buttons | — | "Skip step" does the step for the member; "Back" shows an earlier step again and undoes nothing
E5: "Leave tutorial" button | — | —
S1: state step done: → a check mark with the name of the step, and the next step appears by itself; while an earlier step shows, "Skip step" is "Next"
S2: state off the path: the member did something else → "That's fine. To carry on: ‹step›" with "Undo to the last step"
S3: state finished: → "You made a phone stand" with "Export it", "Start your own" and "Try another"; "Leave tutorial" is "Close"
S4: state returning: the tutorial was left part-way → SCR-SHELL-01 shows "Continue · 2 of 8" and "Start again"
S5: state elsewhere: the control of the action cannot be used now (another workspace, a side of the part that is not seen, a timeline that is rolled back) → the action says the way back to it, and that is ringed
I1: entry: the tutorial card on SCR-SHELL-01, or Help ▸ Tutorials
I2: leaving asks nothing; the project so far is kept as an ordinary project
I3: every tool works as usual during a tutorial; nothing is locked
A1: step text is announced when it changes; the ringed control can be focused with Ctrl/Cmd+J, except in a dialog that waits for an answer
