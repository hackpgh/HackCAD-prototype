---
id: FL-MODEL-04
title: Choose and test a fit
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-8]
realizes: [UC-MODEL-08]
source: [SRC-18#p26, SRC-27#p15]
hash: 1ad8a8ea2b18
pins: [definition@0.10.2, design@0.15.10]
---

N1: start "Hole, socket or part selected" → N2
N2: action "Pick the part that goes in" [SCR-MODEL-09] → N3
N3: action "Choose Clearance, Running, Slip or Press" [SCR-MODEL-09] → N4
N4: action "Enlarged section shows the gap" → N5
N5: decision "Already tested on this printer?" → N9 "yes" | N6 "no"
N6: decision "Print a test piece?" → N7 "yes" | N9 "no, use the default"
N7: action "Print the ring and pick the size that felt right" → N8
N8: action "Value saved to the printer; every use follows" → N9
N9: end "Fit applied"
