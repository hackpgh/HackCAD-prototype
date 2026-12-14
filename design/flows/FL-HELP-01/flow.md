---
id: FL-HELP-01
title: When a hint shows
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
realizes: [UC-HELP-01]
source: [SRC-16#p11]
hash: f1783ea53ed4
pins: [definition@0.2.0]
---

N1: start "A tool starts" [SCR-SHELL-02] → N2
N2: decision "Is there an error or a question?" → N3 "yes" | N4 "no"
N3: end "Always show it" [SCR-HELP-01]
N4: decision "Is guided mode on?" → N5 "yes" | N6 "no"
N5: decision "Successful uses of this tool?" → N7 "0 to 2" | N8 "3 to 5" | N6 "6 or more"
N6: end "No hint"
N7: end "Full sentence with shortcut" [SCR-HELP-01]
N8: end "Short form" [SCR-HELP-01]
