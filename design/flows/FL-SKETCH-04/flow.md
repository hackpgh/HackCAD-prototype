---
id: FL-SKETCH-04
title: A size is added with the Dimension tool
status: active
version: 0.8.11
rev: 0
maturity: draft
area: SKETCH
hash: 5f74a246a1f3
serves: [F-SKT-8, F-SKT-5]
realizes: [UC-SKETCH-06]
source: [SRC-18#p10, SRC-18#p16, SRC-18#p17]
pins: [definition@0.5.1, design@0.10.8]
---

N1: start "D or Dimension is chosen" [SCR-SKETCH-01] → N2
N2: action "One or two items are clicked; the ghost dimension follows the mouse and the hint bar names its kind" [SCR-SKETCH-04] → N3
N3: decision "Can the items be dimensioned?" → N4 "yes" | N5 "no"
N4: action "A click places the label; the value field opens on it" [SCR-SKETCH-04] → N6
N5: action "The hint bar says what to click instead" → N2
N6: decision "Is a number, a name or a formula typed and accepted?" → N7 "yes" | N10 "Esc"
N7: decision "Does it clash with the other rules?" → N8 "yes" | N9 "no"
N8: gate "The conflict card opens; one choice settles it" [DLG-SKETCH-03] → N9
N9: end "The dimension drives the sketch"
N10: end "Nothing is added; Esc goes back one step at a time"
