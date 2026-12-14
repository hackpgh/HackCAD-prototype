---
id: FL-PARAM-01
title: What typing a name in a value field does
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1]
realizes: UC-PARAM-02
source: [SRC-15#p39, SRC-18#p4, SRC-18#p5]
maturity: draft
hash: d859955f2e49
pins: [definition@0.2.0]
---

N1: start "= or a name is typed" [SCR-PARAM-02] → N2
N2: action "List matching parameters with their values" → N3
N3: decision "Enter: do all the names exist?" → N6 "yes" | N4 "no"
N4: decision "Is the new name allowed?" → N5 "yes" | N9 "no"
N5: action "Ask for its value" [DLG-PARAM-01] → N6
N6: decision "Does the formula loop or mix kinds?" → N9 "yes" | N7 "no"
N7: action "Set the value; show it in purple" → N8
N8: end "The field is driven by the parameter"
N9: action "Explain under the field; keep the text" → N10
N10: end "The field stays open, nothing changed"
