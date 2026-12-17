---
id: R-TYPE-005
title: Workspace tabs keep everything
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 5
source: [F-TYPE-3.AC1, F-TYPE-3.AC3, F-TYPE-3.C1, F-TYPE-3.C2, SRC-15#p21, SRC-15#p35, SRC-16#p2, SRC-16#p3]
constrained_by: [A-UI-1]
design: [SCR-SHELL-02.E1, SCR-SHELL-02.I2, SCR-SHELL-02.I3]
requires: [R-TYPE-004]
hash: b9c6e2c36d20
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show the tabs Model, Assembly, Drawing and CAM, in this order, in every project, and Print as the fifth in 3D print projects.
C2: A-UI-1 MUST switch with a click and with Ctrl/Cmd+1 to 5, and ignore the shortcut of a tab that is not shown.
C3: A-UI-1 MUST keep the selection, undo list, unsaved work and each workspace's camera across a switch.
C4: A-UI-1 MUST end an active tool as Esc does before switching, so that nothing is committed by a switch.
C5: A-UI-1 MUST complete a switch within 200 ms, apart from content that is still being computed.
V1: Select, switch and return: the same item is selected.
