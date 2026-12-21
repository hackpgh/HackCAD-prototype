---
id: M-FEAT-1.CR-2
target: M-FEAT-1
kind: clarification
version: 0.19.16
date: 2026-12-20
issue: "#292"
summary: "as built (#292): M-FEAT-1 condition is a parameter and a wanted value (#46); A-API-1 lists hc_execute_later and hc_request_rebuild (#35); A-EVAL-1 lists the step types and modules of shell, draft, split, lip, fits, edge profile and conditions (#41, #44, #45, #46, #47)"
from: 055033730135
to: 47fc7a45b1e3
---

## Clauses

@ F7 replace
- condition: string · optional — name of a yes/no parameter; the feature runs only when it is yes
+ condition: object · optional — the ID of a yes/no parameter and the wanted value, yes or no; the feature runs only while the parameter has that value, and a parameter with no value does not meet it
@ I1 edit
~ A suppressed feature, or one whose condition is [-no,-]{+not met,+} MUST pass its input through unchanged

## Files

(none)
