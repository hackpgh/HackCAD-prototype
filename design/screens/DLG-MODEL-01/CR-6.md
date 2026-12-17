---
id: DLG-MODEL-01.CR-6
target: DLG-MODEL-01
kind: correction
version: 0.8.20
date: 2026-12-17
issue: "#32"
summary: "as built (#32): the tooltip of Suppress is not in quotes, so the screen check reads the button by its name"
pins: [definition@0.4.6]
from: a04336219567
to: e2e7e559519e
---

## Clauses

@ E5 edit
~ Suppress | button | switches the step off and builds the later ones, as Suppress on the step in the history bar (SCR-MODEL-02.E4); its tooltip [-reads-]{+names+} [-"Skips-]{+the step: Skips+} Extrude 1 and builds the later [-steps".-]{+steps.+}

## Files

(none)
