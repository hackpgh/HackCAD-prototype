---
id: SCR-MODEL-02.CR-8
target: SCR-MODEL-02
kind: correction
version: 0.15.4
date: 2026-12-19
issue: "#271"
summary: "Left and Right in the history bar choose the step they reach, rolling back to it as a click does, which brings it into view (R-VIEW-017 C1); as built in #271"
pins: [definition@0.10.0]
from: d25cddfc24cd
to: 23ec41cd5749
---

## Clauses

@ A1 edit
~ the bar is a list in the tab order after the properties panel; Left and Right move between [-steps,-]{+steps and choose the step reached, as a click does (I1),+} Enter edits, Space suppresses, and Ctrl/Cmd+Left or Right moves the step.

## Files

(none)
