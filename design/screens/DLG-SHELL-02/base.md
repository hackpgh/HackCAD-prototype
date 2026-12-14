---
id: DLG-SHELL-02
title: Restore your work
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-2]
satisfies: [F-APP-2.AC2, F-APP-2.AC3]
over: SCR-SHELL-01
source: [SRC-15#p18, SRC-15#p57]
hash: b2d66bd7b53b
pins: [definition@0.2.0]
---

E1: Text "HackCAD closed unexpectedly. Your work on ‹name› was kept" | the recovery data | one row per project that was open
E2: Details "Last change ‹time› · ‹n› changes since you last saved" | the recovery data | —
E3: "Restore" button | — | primary
E4: "Open last saved version" button | — | —
E5: "Decide later" link | — | keeps the recovery data
S1: state never saved: the project has no file → E4 reads "Discard" and asks "Discard work on ‹name›? This can't be undone"
S2: state partly recovered: a change could not be replayed → "Restored up to ‹time›. The last ‹n› changes couldn't be replayed"
S3: state restoring: → a progress bar with the step count
I1: entry: shown by itself at the first start after a crash
I2: "Restore" opens the project with the changes unsaved, and undo goes back through them
A1: focus starts on "Restore"; Esc means "Decide later"
<!-- file: prose.md -->
Shown once after a crash. Restore is the primary choice because losing work is the worse mistake. Deciding later loses nothing.
