---
id: R-TYPE-010
title: When the Print tab appears
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 10
source: [F-TYPE-3.AC1, F-TYPE-3.C1, SRC-15#p21, SRC-15#p35, SRC-18#p29]
constrained_by: [A-UI-1, M-BODY-1]
design: [SCR-SHELL-02.E1]
requires: [R-TYPE-005]
hash: ab6c98d4ab32
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST show the Print tab in a project of any type as soon as one body has the process print.
C2: A-UI-1 MUST remove the tab when no body has the process print and the type is not 3D print, and open Model if Print was the current workspace.
C3: A-UI-1 MUST keep the plate layout in the document when the tab is removed, and show it again when the tab returns.
C4: A-UI-1 MUST NOT switch to the Print workspace by itself when the tab appears.
V1: Marking a body in a machining project adds the tab; undo removes it.
