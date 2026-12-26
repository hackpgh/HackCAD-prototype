---
id: UC-SHELL-02
title: Get work back after a crash
status: active
version: 0.17.1
rev: 1
maturity: draft
area: SHELL
serves: [F-APP-2]
realizes: [F-APP-2.UC-2]
satisfies: [F-APP-2.AC2, F-APP-2.AC3]
persona: [all]
screens: [SCR-SHELL-01, DLG-SHELL-02, SCR-SHELL-02]
flow: FL-SHELL-02
source: [SRC-15#p57]
hash: 62d8422702ed
pins: [definition@0.12.1]
refs: [DLG-SHELL-02, SCR-SHELL-01, SCR-SHELL-02]
---

G1: Carry on from the last finished change.
P1: The app or computer stopped while a project was open.
T1: The member starts HackCAD again.
S1: DLG-SHELL-02 names the project, the time of the last change and the number of unsaved changes.
S2: The member clicks "Restore"; the changes are replayed.
S3: SCR-SHELL-02 opens with the recovered project, and the status bar says "Unsaved changes".
X1: S2 — the member chooses "Open last saved version" → the file opens as saved and the recovery data is deleted
X2: S2 — one change cannot be replayed → the project opens at the point before it, with a message
X3: S2 — the member clicks "Decide later" → the same question is asked at the next start
X4: T1 — a project file is damaged and work saved automatically is there → Open last autosave opens that work, and the damaged file stays as it is (SCR-SHELL-01.S5).
O1: The recovered project is open, can be saved, and can be undone back through the replayed changes.
