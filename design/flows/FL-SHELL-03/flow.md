---
id: FL-SHELL-03
title: Reach a tool that is not showing
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-03]
source: [SRC-16#p4, SRC-16#p33]
hash: 911c041f0a6d
pins: [definition@0.8.1, design@0.13.4]
---

N1: start "Wanted tool is not on the toolbar" [SCR-SHELL-05] → N2
N2: decision "Is the tool's name known?" → N3 "yes" | N5 "no"
N3: action "Ctrl/Cmd+K, type the name" [SCR-SHELL-03] → N4
N4: decision "Does it need a selection?" → N8 "yes" | N9 "no"
N5: decision "Is its tool set on?" → N6 "yes" | N7 "no"
N6: action "Choose the set in the switcher" [SCR-SHELL-05] → N9
N7: action "Turn the set on, or Show all tools" [DLG-SHELL-01] → N6
N8: action "Hint bar asks for the pick" [SCR-HELP-01] → N9
N9: end "Tool active"
