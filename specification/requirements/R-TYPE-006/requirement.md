---
id: R-TYPE-006
title: "Toolbar: tool sets and selection"
status: active
version: pending
rev: 3
page: REQ.TYPE
slot: reqs
order: 6
source: [F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-3.C3, F-TYPE-3.C4, SRC-15#p23, SRC-15#p35, SRC-16#p4, SRC-16#p6, SRC-16#p33]
constrained_by: [A-UI-1, A-PROF-1]
design: [SCR-SHELL-05.E1, SCR-SHELL-05.E2, SCR-SHELL-05.S1, SCR-SHELL-05.S4, SCR-SHELL-05.I2, SCR-SHELL-05.I3, SCR-SHELL-05.I9]
requires: [R-TYPE-004, R-TYPE-001]
hash: c446e23be5c6
refs: [A-UI-1]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST show, at the left of the Model toolbar, a switcher with "Model" and one segment per tool set that is on, and no switcher when none is on.
C2: A-UI-1 MUST change the toolbar group and the library shelves when a segment is chosen, and MUST NOT change the workspace tab.
C3: A-UI-1 MUST show only the tools of the current set that can use the current selection, in the order of the type profile.
C4: A-UI-1 MUST show the type's starting tools when nothing is selected.
C5: A-UI-1 MUST take each tool's rule for usable selections from one tool register that also serves menus, command search and hints.
C6: A-UI-1 MUST keep an active tool visible and highlighted until it ends, whatever is selected.
C7: A-UI-1 MUST move groups that do not fit into a "More ▾" menu.
C8: A-UI-1 MUST go to the Model workspace before a tool of Model starts in another workspace, also when a step of the history is opened there.
C9: A-UI-1 MUST NOT go to the Model workspace for Measure, Job setup and Print plans, which are not tools of Model alone.
V1: With a flat face selected, the toolbar offers Sketch, Push-pull, Fillet and Hole.
