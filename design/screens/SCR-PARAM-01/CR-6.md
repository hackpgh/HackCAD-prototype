---
id: SCR-PARAM-01.CR-6
target: SCR-PARAM-01
kind: correction
version: pending
date: 2026-12-23
issue: "#54"
summary: "as built (#54): the Variants tab is always enabled, with a tooltip saying what variants are, and the panel widens while it is open"
pins: [definition@0.11.2]
from: 5b88cd7400da
to: 6fe24c55e508
---

## Clauses

@ E8 edit
~ Variants tab | beside Values | opens SCR-PARAM-03; [-disabled-]{+always+} [-with-]{+enabled, its tooltip says what variants are;+} the [-reason-]{+panel+} [-until-]{+is+} [-there-]{+wider+} [-are-]{+while+} [-variants;-]{+it is open;+} Values and Variants always show their whole names: where the search field and + Add have no room beside them, those go in a row of their own below, rather than the tabs scrolling

## Files

(none)
