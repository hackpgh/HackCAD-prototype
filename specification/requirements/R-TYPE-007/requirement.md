---
id: R-TYPE-007
title: Change the type, add tool sets, show all tools
status: active
version: pending
rev: 1
page: REQ.TYPE
slot: reqs
order: 7
source: [F-TYPE-1.AC3, F-TYPE-1.AC4, F-TYPE-1.AC5, F-TYPE-1.C3, F-TYPE-1.C4, F-TYPE-1.C5, SRC-15#p4, SRC-18#p29]
constrained_by: [A-DOC-1, A-UI-1]
design: [SCR-SHELL-02.E2, SCR-SHELL-02.I4, DLG-SHELL-01]
requires: [R-TYPE-006, R-APP-002]
hash: 4f785f93c4dc
pins: [specification@0.20.9]
refs: [A-DOC-1, A-UI-1, R-FAB-001]
---

C1: A-UI-1 MUST let the member change the project type and the tool sets at any time from the type chip and from Project ▸ Tool sets.
C2: A-DOC-1 MUST change only the type and tool-set fields when the type or sets change, as one undoable command; units, parameters, features and bodies stay as they are, and the process of a body that the new type would change is written down with it (R-FAB-001.C4).
C3: A-UI-1 MUST apply the new toolbar, shelves and tabs at once, without reopening the project.
C4: A-UI-1 MUST show every registered tool, grouped by craft, while "Show all tools" is on, still marking those that cannot use the selection.
C5: A-UI-1 MUST keep everything made with a tool set when the set is turned off, and still open those features for editing.
V1: The document text before and after a change of type differs only in the type and tool-set fields and in the processes that bodies keep.
