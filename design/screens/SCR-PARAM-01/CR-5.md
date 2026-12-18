---
id: SCR-PARAM-01.CR-5
target: SCR-PARAM-01
kind: correction
version: 0.10.8
date: 2026-12-18
issue: "#219"
summary: "as built (#219): the tabs keep their whole names; with no room beside them the search and + Add go in a row below"
pins: [definition@0.5.0]
from: 0e551af84800
to: 5b88cd7400da
---

## Clauses

@ E8 replace
- Variants tab | beside Values | opens SCR-PARAM-03; disabled with the reason until there are variants
+ Variants tab | beside Values | opens SCR-PARAM-03; disabled with the reason until there are variants; Values and Variants always show their whole names: where the search field and + Add have no room beside them, those go in a row of their own below, rather than the tabs scrolling

## Files

(none)
