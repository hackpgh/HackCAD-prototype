---
id: FL-PARAM-05
title: Let a switch turn a feature on or off
status: active
version: 0.16.7
rev: 0
maturity: draft
area: PARAM
serves: [F-PRM-4]
realizes: [UC-PARAM-05]
hash: aa5d7d8f82d2
pins: [definition@0.11.1]
---

N1: start "The member opens the pattern's panel, or right-clicks the feature ▸ Only when" [SCR-PARAM-04] → N2
N2: action "In the Condition row choose magnets = yes (SCR-PARAM-04)" [SCR-PARAM-04] → N3
N3: decision "there is no yes/no parameter yet?" → N7 "yes" | N4 "no"
N4: action "In the Parameters panel switch magnets to no. The holes disappear, and the…" → N5
N5: action "Hover the greyed step to read its condition" → N6
N6: end "One switch adds and removes the holes"
N7: end "the row offers New yes/no parameter"
