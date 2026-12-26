---
id: FL-SKETCH-02
title: What happens when a rule or size is added
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-3, F-SKT-5]
realizes: [UC-SKETCH-02, UC-SKETCH-03]
source: [SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 3168f20b8b4d
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "A rule or a size is added" [SCR-SKETCH-01] → N2
N2: decision "Is it already implied?" → N3 "yes" | N4 "no"
N3: action "Drop it and show a brief note" → N10
N4: decision "Does it clash with other rules?" → N5 "yes" | N9 "no"
N5: action "Mark the items red and explain; change nothing" [DLG-SKETCH-03] → N6
N6: decision "Which one wins?" → N7 "keep new" | N10 "keep old" | N8 "make it a reference"
N7: action "Remove the clashing rule and add the new one" → N10
N8: action "Show the measured value in grey brackets" → N10
N9: action "Add it and solve" → N10
N10: end "The sketch is consistent"
