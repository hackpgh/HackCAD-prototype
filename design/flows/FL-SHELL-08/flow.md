---
id: FL-SHELL-08
title: Change a personal setting
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-08]
source: [SRC-16#p11]
hash: 4b99a7cc051d
pins: [definition@0.2.0]
---

N1: start "Something does not suit me" → N2
N2: action "Find the setting" [SCR-SHELL-03] → N3
N3: action "Change it; it applies at once" [DLG-SHELL-03] → N4
N4: decision "Can the profile folder be reached?" → N5 "yes" | N6 "no"
N5: end "Stored for the member everywhere"
N6: action "Store on this computer and copy when it is back" → N5
