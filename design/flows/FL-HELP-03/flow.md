---
id: FL-HELP-03
title: From failure to fix
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
realizes: [UC-HELP-03]
source: [SRC-16#p14]
hash: 965eef597408
pins: [definition@0.2.0]
---

N1: start "A feature fails to build" [SCR-SHELL-02] → N2
N2: decision "Was a reference lost?" → N3 "yes" | N4 "no"
N3: action "Ask for the edge or face again; highlight the closest" [SCR-HELP-03] → N8
N4: decision "Is there a value that works?" → N5 "yes" | N6 "no"
N5: action "Offer it as a button" [SCR-HELP-03] → N7
N6: action "Offer another tool or Edit" [SCR-HELP-03] → N7
N7: decision "Member's choice?" → N8 "a fix" | N9 "Suppress" | N10 "close the card"
N8: end "Feature builds; later steps rebuild"
N9: end "Feature skipped, kept in the history"
N10: end "Feature stays red; other work continues"
