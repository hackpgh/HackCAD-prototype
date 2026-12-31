---
id: SCR-ELEC-02.CR-5
target: SCR-ELEC-02
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): the design check of the model looks at the E-stop, batteries and cables too"
pins: [definition@0.12.4]
from: d30cd1113573
to: 3a7feeda5cef
---

## Clauses

@ E8 edit
~ Design check result | the last check | "0 errors · 0 unrouted", or a list; clicking a row zooms to the place and offers what repairs [-it-]{+it; a line below says that emergency stops, batteries, cables and modules are checked with the board closed+}

## Files

(none)
