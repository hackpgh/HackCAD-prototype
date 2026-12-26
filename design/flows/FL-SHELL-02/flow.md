---
id: FL-SHELL-02
title: Open or start a project
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-01, UC-SHELL-02, UC-SHELL-10]
source: [SRC-15#p48, SRC-15#p57, SRC-16#p2]
hash: 30142f13be94
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "Start HackCAD" → N2
N2: decision "Did the last session crash?" → N3 "yes" | N6 "no"
N3: decision "Restore the work?" [DLG-SHELL-02] → N4 "Restore" | N5 "Last saved version"
N4: action "Replay the recorded changes" → N13
N5: action "Open the saved file" → N13
N6: decision "New or existing?" [SCR-SHELL-01] → N7 "new" | N8 "existing"
N7: action "Choose type, tool sets, name and units" [SCR-SHELL-01] → N13
N8: decision "Can the file be read?" → N10 "yes" | N9 "no"
N9: action "Say why; offer the last autosave" [SCR-SHELL-01] → N6
N10: decision "Which version wrote it?" → N13 "same" | N11 "older" | N12 "newer"
N11: action "Upgrade it in memory" → N13
N12: action "Say it is newer; keep unknown data" [SCR-SHELL-01] → N13
N13: end "Project open" [SCR-SHELL-02]
