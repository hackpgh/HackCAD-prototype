---
id: DLG-SHELL-02
title: Restore your work
status: active
version: 0.4.1
rev: 2
maturity: draft
area: SHELL
serves: [F-APP-2]
satisfies: [F-APP-2.AC2, F-APP-2.AC3]
over: SCR-SHELL-01
source: [SRC-15#p18, SRC-15#p57]
hash: aed2a4ccdd2e
pins: [definition@0.12.1, design@0.17.1]
---

E1: Text "HackCAD closed unexpectedly. Your work on ‹name› was kept" | the recovery data | one project at a time, the last one changed first; "untitled" when it has no name
E2: Details "Last change ‹time› · ‹n› changes since you last saved" | the recovery data | —
E3: "Restore" button | — | primary
E4: "Open last saved version" button | — | —
E5: "Decide later" link | — | keeps the recovery data
S1: state never saved: the project has no file → E4 reads "Discard" and asks "Discard work on ‹name›? This can't be undone"
S2: state partly recovered: a change could not be replayed → "Restored up to ‹time›. The last ‹n› changes couldn't be replayed"
S3: state restoring: → nothing is shown: 10,000 changes take well under a second
S4: state cannot restore: neither the saved file nor a recovery copy is there → "‹name› can't be restored. ‹reason›" with "Close"; the recovery data is kept
I1: entry: shown by itself at the first start after a crash
I2: "Restore" opens the project with the changes unsaved, and undo goes back through them
A1: focus starts on "Restore"; Esc means "Decide later"
