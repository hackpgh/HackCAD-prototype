---
id: R-FAB-004
title: Filter the model tree by process
status: active
version: 0.2.0
rev: 0
page: REQ.FAB
slot: reqs
order: 4
source: [F-FAB-1.C4, F-FAB-1.AC4]
constrained_by: [A-UI-1, M-BODY-1]
design: [SCR-WOOD-09.E3, SCR-WOOD-09.S2]
requires: [R-FAB-001]
hash: 99694de261bc
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST offer a filter above the model tree with All and each process that occurs in the project.
C2: A-UI-1 MUST show only bodies of the chosen process and the groups that contain them, with the line "Showing print only · Show all".
C3: A-UI-1 MUST NOT hide anything in the view, change the selection or change the document when the filter changes.
C4: A-UI-1 MUST keep the filter until it is cleared or the project is closed, and add a body to the list as soon as its process matches.
V1: The tree shows exactly the matching bodies, and nothing else changes.
