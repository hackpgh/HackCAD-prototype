---
id: FL-MODEL-01
title: Select, preview, commit
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-2]
realizes: [UC-MODEL-01]
source: [SRC-16#p5, SRC-16#p6]
hash: f0007caba729
pins: [definition@0.2.0]
---

N1: start "Tool chosen" → N2
N2: decision "Does the selection fit the tool?" → N4 "yes" | N3 "no"
N3: action "Hint bar asks for a pick" → N2
N4: action "Ghost follows drag or typing" [SCR-MODEL-05] → N5
N5: decision "Can it be built?" → N7 "yes" | N6 "no"
N6: action "Red ghost with the reason; model unchanged" → N4
N7: decision "Enter or Esc?" → N8 "Enter" | N9 "Esc"
N8: end "Step added to the history and selected"
N9: end "Nothing has changed"
