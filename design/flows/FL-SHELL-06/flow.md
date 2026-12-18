---
id: FL-SHELL-06
title: Pictures or compact
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-06]
source: [SRC-16#p11, SRC-28#p22]
hash: 6848a2f4ddcb
pins: [definition@0.5.1, design@0.10.8]
---

N1: start "Toolbar appears" [SCR-SHELL-05] → N2
N2: decision "Has the member chosen before?" → N3 "yes" | N4 "no"
N3: end "Use the member's choice"
N4: decision "Is guided mode on?" → N5 "yes" | N9 "no"
N5: action "Show picture cards" [SCR-SHELL-05] → N6
N6: decision "Every tool on the bar used 20 times, offer not made yet?" → N7 "yes" | N10 "no"
N7: decision "Hide the pictures?" [SCR-SHELL-05] → N8 "Hide pictures" | N11 "Keep them"
N8: action "Store the choice" → N9
N9: end "Compact buttons with hover pictures"
N10: end "Pictures stay"
N11: action "Store that the offer was made" → N10
