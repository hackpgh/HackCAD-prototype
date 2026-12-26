---
id: UC-SHELL-10
title: Save a project and open it elsewhere
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-1]
realizes: [F-APP-1.UC-1, F-APP-1.UC-2]
satisfies: [F-APP-1.AC1, F-APP-1.AC2, F-APP-1.AC3, F-APP-1.AC5]
persona: [all]
screens: [SCR-SHELL-02, SCR-SHELL-04, SCR-SHELL-01]
flow: FL-SHELL-02
source: [SRC-15#p48, SRC-16#p10]
hash: a9f8a8162757
pins: [definition@0.12.1, design@0.17.1]
---

G1: Carry on with the same project on another computer.
P1: A project is open.
T1: The member is leaving this computer.
S1: The member presses Ctrl/Cmd+S in SCR-SHELL-02; the first time, the system dialog suggests the project name.
S2: SCR-SHELL-04 says "Saved".
S3: On the other computer the member clicks "Open…" on SCR-SHELL-01 and picks the file.
S4: The member changes the units in SCR-SHELL-04 to the ones they prefer there; no size changes.
X1: S1 — the disk is full or the file is locked → "Can't save: ‹reason›" with "Save as…"; the file on disk is untouched
X2: S3 — the file is older → it opens, and the first save upgrades it after keeping a copy of the original
X3: S3 — the file is newer → a notice says so, and unknown data is kept
O1: The project is open with the same history, sizes and library parts.
