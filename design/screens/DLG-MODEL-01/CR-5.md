---
id: DLG-MODEL-01.CR-5
target: DLG-MODEL-01
kind: correction
version: 0.8.19
date: 2026-12-17
issue: "#32"
summary: "as built (#32): Suppress in the card is enabled and switches the step off"
pins: [definition@0.4.6]
from: 48523f3c8569
to: a04336219567
---

## Clauses

@ E5 edit
~ Suppress | button | [-skips-]{+switches+} the step{+ off+} and builds the later [-ones;-]{+ones,+} [-while-]{+as+} [-nothing-]{+Suppress+} [-switches-]{+on+} [-a-]{+the+} step [-off-]{+in+} [-yet,-]{+the+} [-it-]{+history+} [-is-]{+bar+} [-disabled and-]{+(SCR-MODEL-02.E4);+} its tooltip [-says-]{+reads+} [-so.-]{+"Skips Extrude 1 and builds the later steps".+}

## Files

(none)
