---
id: A-API-1.CR-4
target: A-API-1
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): functions for newer files, recovery data and the save state"
from: d84b919c3a0c
to: cd87da9ac2e6
---

## Clauses

@ P12 insert after P11
+ provides: `hc_open_newer` and `hc_newer_app_version` — open a file of a newer HackCAD after the member agreed, and name that version
@ P13 insert after P12
+ provides: `hc_use_recovery`, `hc_tick` and `hc_get_save_state` — where recovery data goes, the beat that starts recovery copies, and what the status bar shows
@ P14 insert after P13
+ provides: `hc_list_recoverable`, `hc_restore` and `hc_discard_recovery` — the projects that a crash left behind

## Files

(none)
