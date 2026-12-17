---
id: R-TYPE-003
title: Create a project on the start screen
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 3
source: [F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.AC5, F-TYPE-1.C1, SRC-24#p2, SRC-25#p2, SRC-27#p2]
constrained_by: [A-UI-1, A-PROF-1]
design: [SCR-SHELL-01, UC-SHELL-01]
requires: [R-TYPE-001]
hash: e49e3b6a7bd1
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show the start screen when the app starts without a file and after a project is closed.
C2: A-UI-1 MUST show one card per project type, with none selected, and enable "Create" only when a type is selected and the name is usable.
C3: A-UI-1 MUST set the units to the selected type's default until the member chooses units, and offer the tool sets the type does not already include.
C4: A-UI-1 MUST use "untitled" for an empty name, and refuse a name with any of \ / : * ? " < > |, a name ending in a space or point, and names reserved by Windows (such as CON).
C5: A-UI-1 MUST open the new project in the Model workspace with the chosen type, name, units and tool sets, and no bodies.
C6: A-UI-1 MUST create the project on Enter in the name field and on a double-click on a card.
V1: The first step of every tutorial works as written.
