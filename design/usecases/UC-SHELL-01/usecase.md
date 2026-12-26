---
id: UC-SHELL-01
title: Start a project for my craft
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-1, F-APP-1]
realizes: [F-TYPE-1.UC-1, F-APP-1.UC-3]
satisfies: [F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.AC5, F-APP-1.AC6]
actors: [member]
persona: [all]
screens: [SCR-SHELL-01, SCR-SHELL-02]
flow: FL-SHELL-02
source: [SRC-24#p2, SRC-25#p2, SRC-27#p2, SRC-23#p3]
hash: e50c2ed08cb1
pins: [definition@0.12.1, design@0.17.1]
---

G1: Open an empty project with the right units, tools and shelves, or return to recent work.
P1: HackCAD is running with no project open.
T1: The member starts HackCAD or closes a project.
S1: On SCR-SHELL-01 the member clicks a type card, such as "3D print".
S2: Under "Add tool sets" the member turns on what else the project needs, such as "+ Motion" and "+ Electronics".
S3: The member types the project name and leaves or changes the units.
S4: The member clicks "Create"; SCR-SHELL-02 opens on the Model workspace.
X1: S1 — the member clicks a recent project → it opens as it was saved
X2: S1 — the member clicks a template → the project opens with that model, in the chosen units
X3: S1 — the recent file is missing → "Locate…" finds it or "Remove from list" drops it
X4: S3 — the name has a character files cannot use → the field says which, and Create waits
O1: An unsaved project of that type is open. The toolbar and library show the type's tools and shelves, plus those of the added sets.
