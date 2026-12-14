---
id: FL-SHELL-07
title: Choose a look
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-07]
source: [SRC-26#p16, SRC-24#p19]
hash: bca3928aceec
pins: [definition@0.2.0]
---

N1: start "Open Appearance" [SCR-SHELL-09] → N2
N2: decision "Is a body selected?" → N4 "yes" | N3 "no"
N3: action "Panel asks for a body" [SCR-SHELL-09] → N2
N4: action "Click a swatch" [SCR-SHELL-09] → N5
N5: decision "Is it wood?" → N6 "yes" | N7 "no"
N6: action "Turn the grain arrow" [SCR-SHELL-09] → N7
N7: decision "Print colours or materials?" [SCR-SHELL-06] → N8 "materials" | N9 "print colours"
N8: end "Realistic preview"
N9: end "Filament colours"
