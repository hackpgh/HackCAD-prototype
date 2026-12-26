---
id: FL-SHELL-05
title: See-through and the status block
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-05]
source: [SRC-16#p6, SRC-16#p7]
hash: 223113cce1b7
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "A part is selected or moving" → N2
N2: decision "Are other parts in front of it?" → N3 "yes" | N4 "no"
N3: action "Fade them; keep dashed edges" [SCR-SHELL-02] → N4
N4: decision "References, free or faded parts to report?" → N5 "yes" | N7 "no"
N5: action "Show the pill with counts" [SCR-SHELL-08] → N6
N6: decision "Pill clicked or B pressed?" → N8 "yes" | N7 "no"
N7: end "View continues"
N8: action "List references, free parts and see-through state" [SCR-SHELL-08] → N7
