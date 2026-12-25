---
id: SCR-SHELL-01.CR-6
target: SCR-SHELL-01
kind: revision
version: pending
date: 2026-12-25
issue: 348
summary: how Open last autosave opens a project (#348, SRC-45)
pins: [definition@0.11.2]
from: 8c575dd37d69
to: da314ed2f58c
---

## Clauses

@ meta.serves
- [F-TYPE-1, F-APP-1 (E2 E3 E6 E7 E8), F-TYPE-3 (E4), F-LIB-3 (E9), F-APP-4 (E10)]
+ [F-TYPE-1, F-APP-1 (E2 E3 E6 E7 E8), F-TYPE-3 (E4), F-LIB-3 (E9), F-APP-4 (E10), F-APP-2 (S5)]
@ meta.source
- [SRC-15#p5, SRC-15#p38, SRC-16#p2, SRC-24#p2, SRC-25#p2, SRC-27#p2]
+ [SRC-45, SRC-15#p5, SRC-15#p38, SRC-16#p2, SRC-24#p2, SRC-25#p2, SRC-27#p2]
@ S5 edit
~ state cannot open: the chosen file is damaged → a message above the list says "‹name› can't be opened: ‹reason›"; "Open last autosave" is offered when there is [-one-]{+one, with its date and time in the tip; it opens as a project without a file name, and the hint bar says "Opened from the autosave of ‹date and time› · Save it under a new name"+}

## Files

(none)
